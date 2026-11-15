#include "StylizedViewExtension.h"
#include "OutlineShaders.h"
#include "HatchingShaders.h"
#include "MotionMaskShaders.h"
#include "SystemTextures.h"
#include "StylizedPostFXRenderData.h"

#include "PostProcess/PostProcessMaterialInputs.h"
#include "ScreenPass.h"
#include "SceneView.h"
#include "RenderGraphBuilder.h"
#include "GlobalRenderResources.h"
#include "TextureResource.h"

FStylizedViewExtension::FStylizedViewExtension(const FAutoRegister& AutoRegister)
	: FSceneViewExtensionBase(AutoRegister) {}

const FStylizedPostFXBlendData* FStylizedViewExtension::FindBlendData(const FSceneView& View)
{
	FBlendableEntry* Iterator = nullptr;
	const FStylizedPostFXBlendData* Result = nullptr;

	while (const FStylizedPostFXBlendData* Data = View.FinalPostProcessSettings.BlendableManager.IterateBlendables<FStylizedPostFXBlendData>(Iterator))
	{
		Result = Data;
	}
	return Result;
}

// Повернули камеру на угол a -> картинка на экране сдвинулась примерно на a * UnitsPerRadian
// (в единицах ScreenPos, где высота экрана = 1). Сдвигаем узор штрихов туда же — и он «стоит» в мире.
FVector2f FStylizedViewExtension::UpdateHatchCameraOffset(const FSceneView& View)
{
	FHatchCameraState& S = HatchCameraStates.FindOrAdd(View.GetViewKey());   // 0 — view без состояния

	const float Yaw   = FMath::DegreesToRadians(View.ViewRotation.Yaw);
	const float Pitch = FMath::DegreesToRadians(View.ViewRotation.Pitch);

	if (S.bValid)
	{
		const float TanHalfFovY    = 1.f / FMath::Max((float)View.ViewMatrices.GetProjectionMatrix().M[1][1], 1e-4f);
		const float UnitsPerRadian = 0.5f / TanHalfFovY;

		// FindDeltaAngleRadians — кратчайшая разница, без скачка при переходе 180° -> -180°
		S.Offset.X += FMath::FindDeltaAngleRadians(S.PrevYaw,   Yaw)   * UnitsPerRadian;
		S.Offset.Y += FMath::FindDeltaAngleRadians(S.PrevPitch, Pitch) * UnitsPerRadian;
	}

	S.PrevYaw   = Yaw;
	S.PrevPitch = Pitch;
	S.bValid    = true;

	return FVector2f(S.Offset);
}

void FStylizedViewExtension::SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& View, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled)
{
	if (Pass == EPostProcessingPass::AfterDOF)
	{
		InOutPassCallbacks.Add(FPostProcessingPassDelegate::CreateRaw(this, &FStylizedViewExtension::Outline_RenderThread));
	}
}

FRDGTextureRef FStylizedViewExtension::AddMotionMaskPass(FRDGBuilder& GraphBuilder, const FSceneView& View,
	const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data)
{
	const FStylizedMotionRenderParams& M = Data.Motion;
	if (!M.bEnabled)
	{
		return nullptr;
	}

	// Маска того же размера, что и картинка сцены — читать её можно теми же UV
	const FRDGTextureDesc Desc = FRDGTextureDesc::Create2D(SceneColor.Texture->Desc.Extent, PF_G16R16F,
		FClearValueBinding::Black, TexCreate_RenderTargetable | TexCreate_ShaderResource);
	FRDGTextureRef MaskTexture = GraphBuilder.CreateTexture(Desc, TEXT("Stylized.MotionMask"));
	const FScreenPassRenderTarget MaskTarget(MaskTexture, SceneColor.ViewRect, ERenderTargetLoadAction::EClear);

	// История этого view (если размер совпадает — иначе начинаем заново)
	TUniquePtr<FMotionHistory>& HistoryPtr = MotionHistories.FindOrAdd(View.GetViewKey());
	if (!HistoryPtr.IsValid())
	{
		HistoryPtr = MakeUnique<FMotionHistory>();
	}
	const bool bHasHistory = HistoryPtr->Texture.IsValid()
		&& HistoryPtr->Texture->GetDesc().Extent == Desc.Extent;

	FMotionMaskPS::FParameters* P = GraphBuilder.AllocParameters<FMotionMaskPS::FParameters>();
	P->View                = View.ViewUniformBuffer;
	P->SceneTexturesStruct = Inputs.SceneTextures.SceneTextures;
	P->Output              = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(MaskTarget));
	P->HistoryTexture      = bHasHistory ? GraphBuilder.RegisterExternalTexture(HistoryPtr->Texture) : GSystemTextures.GetBlackDummy(GraphBuilder);
	P->HistorySampler      = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp>::GetRHI();
	P->bHasHistory         = bHasHistory ? 1u : 0u;
	P->MinSpeed            = M.MinSpeed;
	P->MaxSpeed            = M.MaxSpeed;
	P->RiseSpeed           = M.RiseSpeed;
	P->FallSpeed           = M.FallSpeed;
	P->RenderTargets[0]    = MaskTarget.GetRenderTargetBinding();

	TShaderMapRef<FMotionMaskPS> PixelShader(GetGlobalShaderMap(View.GetFeatureLevel()));
	AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Motion Mask"), View,
		FScreenPassTextureViewport(MaskTarget), FScreenPassTextureViewport(SceneColor), PixelShader, P);

	// Сохранить результат как историю на следующий кадр
	GraphBuilder.QueueTextureExtraction(MaskTexture, &HistoryPtr->Texture);

	return MaskTexture;
}

FScreenPassTexture FStylizedViewExtension::AddHatchingPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data, FRDGTextureRef MotionMask)
{
	const FStylizedHatchingRenderParams& H = Data.Hatching;

	FScreenPassRenderTarget Output = FScreenPassRenderTarget::CreateFromInput(GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.Hatching"));

	FRHITexture* PaperRHI = H.PaperTexture ? H.PaperTexture->TextureRHI.GetReference() : nullptr;

	FHatchingPS::FParameters* P = GraphBuilder.AllocParameters<FHatchingPS::FParameters>();

	P->View = View.ViewUniformBuffer;
	P->SceneTexturesStruct = Inputs.SceneTextures.SceneTextures;
	P->Input = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(SceneColor));
	P->Output = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Output));

	P->SceneColorTexture = SceneColor.Texture;
	P->SceneColorSampler = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();

	P->PaperTexture = PaperRHI ? PaperRHI : GWhiteTexture->TextureRHI.GetReference();
	P->PaperSampler = TStaticSamplerState<SF_Bilinear, AM_Wrap, AM_Wrap>::GetRHI();
	P->bPaperEnabled = PaperRHI ? 1u : 0u;
	P->PaperTextureSize = FMath::Max(H.PaperTextureSize, 0.001f);
	P->PaperIntensity = H.PaperIntensity;

	P->HatchMinDist = H.MinDist;
	P->HatchMaxDist = H.MaxDist;

	P->MinAO = H.MinAO;
	P->MaxAO = H.MaxAO;

	P->HatchColor = FVector3f(H.Color.R, H.Color.G, H.Color.B);
	P->HatchBrightness = H.Brightness;
	P->bUseSceneColor = H.bUseSceneColor ? 1u : 0u;

	P->bPaperWorldSpace       = H.bPaperWorldSpace ? 1u : 0u;
	P->PaperScreenScale       = FMath::Max(H.PaperScreenScale, 0.001f);
	P->PaperThicknessAmount   = H.PaperThicknessAmount;
	P->PaperBackgroundOpacity = H.PaperBackgroundOpacity * Data.Weight;

	P->bHardMask = H.bHardMask ? 1u : 0u;
	// Густота линий под разрешение: Line Count подобран для ReferenceHeight пикселей по высоте
	P->ResolutionScale = H.bScaleWithResolution
		? (float)View.UnscaledViewRect.Height() / FMath::Max(H.ReferenceHeight, 1.f)
		: 1.f;

	// Состояние обновляем всегда, чтобы при включении галочки не было скачка
	const FVector2f CameraOffset = UpdateHatchCameraOffset(View);
	P->HatchOffset = H.bLockToCameraRotation ? CameraOffset : FVector2f::ZeroVector;

	// Маска движения: если её нет — чёрная заглушка и флаг 0
	P->MotionMaskTexture = MotionMask ? MotionMask : GSystemTextures.GetBlackDummy(GraphBuilder);
	P->MotionMaskSampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp>::GetRHI();
	P->bMotionEnabled    = MotionMask ? 1u : 0u;
	P->MotionThicken     = H.MotionThicken;

	P->bWorldAligned           = H.bWorldAligned ? 1u : 0u;
	P->WorldScale              = FMath::Max(H.WorldScale, 1.f);
	P->WorldProjectionContrast = H.WorldProjectionContrast;
	P->TotalBlack              = H.TotalBlack;
	P->TotalBlackSoftness      = FMath::Max(H.TotalBlackSoftness, 0.0001f);

	P->ShadowDepthOpacity    = H.ShadowDepthOpacity * Data.Weight;
	P->ShadowDepthPower      = FMath::Max(H.ShadowDepthPower, 0.01f);
	P->ShadowDepthPaperNoise = H.ShadowDepthPaperNoise;

	for (int32 i = 0; i < 4; ++i)
	{
		const FStylizedHatchingLayerParams& L = H.Layers[i];
		P->LayerExtra[i] = FVector4f(L.LineDensityVariation, L.bUseAO ? 1.f : 0.f, 0.f, 0.f);

		P->LayerMask[i] = FVector4f(L.MinLightness, L.MaxLightness, L.bEnabled ? 1.0f : 0.0f, L.LineOpacity * Data.Weight);
		P->LayerLines[i] = FVector4f(L.LineCount, L.LineAngle, L.LineThickness, L.LineSoftness);
		P->LayerVoronoi[i] = FVector4f(L.VoronoiDensity, L.VoronoiRandomSeed, L.VoronoiMaxLineRotation, FMath::Max(L.VoronoiSkew, 0.01f));
	}

	P->RenderTargets[0] = Output.GetRenderTargetBinding();

	TShaderMapRef<FHatchingPS> PixelShader(GetGlobalShaderMap(View.GetFeatureLevel()));
	AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Hatching"), View, FScreenPassTextureViewport(Output), FScreenPassTextureViewport(SceneColor), PixelShader, P);

	return MoveTemp(Output);
}

FScreenPassTexture FStylizedViewExtension::Outline_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs)
{
	FScreenPassTexture SceneColor = FScreenPassTexture::CopyFromSlice(GraphBuilder, Inputs.GetInput(EPostProcessMaterialInput::SceneColor));

	const FStylizedPostFXBlendData* Data = FindBlendData(View);

	if (Data && Data->Hatching.bEnabled && SceneColor.IsValid() && Inputs.SceneTextures.SceneTextures)
	{
		// Маска движения считается один раз и отдаётся всем, кому нужна (сейчас — hatching)
		FRDGTextureRef MotionMask = AddMotionMaskPass(GraphBuilder, View, Inputs, SceneColor, *Data);
		SceneColor = AddHatchingPass(GraphBuilder, View, Inputs, SceneColor, *Data, MotionMask);
	}

	const bool bRun = Data && Data->Outline.bEnabled && SceneColor.IsValid() && Inputs.SceneTextures.SceneTextures;

	if (!bRun)
	{
		if (Inputs.OverrideOutput.IsValid())
		{
			AddDrawTexturePass(GraphBuilder, View, SceneColor, Inputs.OverrideOutput);
			return Inputs.OverrideOutput;
		}
		return SceneColor;
	}

	const FStylizedOutlineRenderParams& O = Data->Outline;
	const FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(View.GetFeatureLevel());

	const FRDGTextureDesc MaskDesc = FRDGTextureDesc::Create2D(SceneColor.Texture->Desc.Extent, PF_R8, FClearValueBinding::Black, TexCreate_RenderTargetable | TexCreate_ShaderResource);

	FRDGTextureRef MaskTexture = GraphBuilder.CreateTexture(MaskDesc, TEXT("Stylized.OutlineMask"));
	const FScreenPassRenderTarget MaskTarget(MaskTexture, SceneColor.ViewRect, ERenderTargetLoadAction::EClear);
	{
		FOutlineMaskPS::FParameters* P = GraphBuilder.AllocParameters<FOutlineMaskPS::FParameters>();
		P->View                 = View.ViewUniformBuffer;
		P->SceneTexturesStruct  = Inputs.SceneTextures.SceneTextures;
		P->Output               = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(MaskTarget));
		P->KernelSizeMin        = O.KernelSizeMin;
		P->KernelSizeMax        = O.KernelSizeMax;
		P->DepthThresholdStart  = O.DepthThresholdStart;
		P->DepthThresholdEnd    = O.DepthThresholdEnd;
		P->NormalThresholdStart = O.NormalThresholdStart;
		P->NormalThresholdEnd   = O.NormalThresholdEnd;
		P->OutlineMinDist       = O.MinDist;
		P->OutlineMaxDist       = O.MaxDist;
		P->Intensity            = Data->Weight;
		P->IgnoredStencil       = O.IgnoredStencilValue;
		P->bSkipFoliage         = O.bSkipFoliage ? 1u : 0u;
		P->RenderTargets[0]     = MaskTarget.GetRenderTargetBinding();

		TShaderMapRef<FOutlineMaskPS> PixelShader(ShaderMap);
		AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Outline Mask"), View, FScreenPassTextureViewport(MaskTarget), FScreenPassTextureViewport(SceneColor), PixelShader, P);
	}

	FScreenPassRenderTarget Output = Inputs.OverrideOutput;
	if (!Output.IsValid())
	{
		Output = FScreenPassRenderTarget::CreateFromInput(
			GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.Outline"));
	}
	{
		FRHITexture* NoiseRHI = O.NoiseTexture ? O.NoiseTexture->TextureRHI.GetReference() : nullptr;

		FOutlineCompositePS::FParameters* P = GraphBuilder.AllocParameters<FOutlineCompositePS::FParameters>();
		P->View                = View.ViewUniformBuffer;
		P->SceneTexturesStruct = Inputs.SceneTextures.SceneTextures;
		P->Output              = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Output));
		P->Input               = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(SceneColor));

		P->SceneColorTexture   = SceneColor.Texture;
		P->SceneColorSampler   = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();
		P->OutlineMaskTexture  = MaskTexture;
		
		P->OutlineMaskSampler  = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp>::GetRHI();
		P->NoiseTexture        = NoiseRHI ? NoiseRHI : GWhiteTexture->TextureRHI.GetReference();
		P->NoiseSampler        = TStaticSamplerState<SF_Bilinear, AM_Wrap, AM_Wrap>::GetRHI();

		P->OutlineColor        = FVector3f(O.Color.R, O.Color.G, O.Color.B);
		P->OutlineBrightness   = O.Brightness;
		P->bUseSceneColor      = O.bUseSceneColor ? 1u : 0u;
		P->SceneColorSearchRadius   = O.SceneColorSearchRadius;
		P->SceneColorDepthTolerance = O.SceneColorDepthTolerance;
		P->bNoiseEnabled       = (O.bNoiseEnabled && NoiseRHI) ? 1u : 0u;
		P->NoiseTextureSize    = FMath::Max(O.NoiseTextureSize, 0.001f);
		P->NoiseStrength       = O.NoiseStrength;
		P->NoiseMinDist        = O.NoiseMinDist;
		P->NoiseMaxDist        = O.NoiseMaxDist;
		P->RenderTargets[0]    = Output.GetRenderTargetBinding();

		TShaderMapRef<FOutlineCompositePS> PixelShader(ShaderMap);
		AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Outline Composite"), View, FScreenPassTextureViewport(Output), FScreenPassTextureViewport(SceneColor), PixelShader, P);
	}

	return MoveTemp(Output);
}
