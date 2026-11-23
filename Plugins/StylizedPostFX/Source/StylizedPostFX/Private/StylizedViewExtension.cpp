#include "StylizedViewExtension.h"
#include "OutlineShaders.h"
#include "HatchingShaders.h"
#include "MotionMaskShaders.h"
#include "ColorShaders.h"
#include "SystemTextures.h"
#include "StylizedPostFXRenderData.h"

#include "PostProcess/PostProcessMaterialInputs.h"
#include "ScreenPass.h"
#include "SceneView.h"
#include "RenderGraphBuilder.h"
#include "GlobalRenderResources.h"
#include "TextureResource.h"

// Одноканальная текстура (Grayscale, Alpha/BC4, G8...): в шейдере значение только в R, G и B = 0
static bool IsSingleChannel(FRHITexture* Texture)
{
	return Texture && GPixelFormats[Texture->GetFormat()].NumComponents == 1;
}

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
		InOutPassCallbacks.Add(FPostProcessingPassDelegate::CreateRaw(this, &FStylizedViewExtension::PostFX_RenderThread));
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

FScreenPassTexture FStylizedViewExtension::AddCellShaderPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data)
{
	const FStylizedCellShaderRenderParams& C = Data.CellShader;

	FScreenPassRenderTarget Output = FScreenPassRenderTarget::CreateFromInput(GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.CellShader"));

	FCellShaderPS::FParameters* P = GraphBuilder.AllocParameters<FCellShaderPS::FParameters>();
	P->View                = View.ViewUniformBuffer;
	P->SceneTexturesStruct = Inputs.SceneTextures.SceneTextures;
	P->Output              = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Output));
	P->Input               = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(SceneColor));
	P->SceneColorTexture   = SceneColor.Texture;
	P->SceneColorSampler   = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();

	P->ColorCount        = FMath::Max(C.ColorCount, 1.f);
	P->SmoothGradient    = C.SmoothGradient;
	P->SmoothStepPower   = C.SmoothStepPower;
	P->MetallicStepScale = FMath::Max(C.MetallicStepScale, 0.01f);
	P->QuantizeAmount    = C.QuantizeAmount;
	P->ChromaticEffect   = C.ChromaticEffect;
	P->CellMinDist       = C.MinDist;
	P->CellMaxDist       = C.MaxDist;
	P->Intensity         = Data.Weight;
	P->bHasCurve         = C.bHasCurve ? 1u : 0u;

	for (int32 i = 0; i < FStylizedCellShaderRenderParams::CurveSamples; ++i)
	{
		P->CellCurve[i] = C.bHasCurve ? C.Curve[i] : FVector4f(1.f, 1.f, 1.f, 0.f);
	}
	P->RenderTargets[0] = Output.GetRenderTargetBinding();

	TShaderMapRef<FCellShaderPS> PixelShader(GetGlobalShaderMap(View.GetFeatureLevel()));
	AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Cell Shader"), View, FScreenPassTextureViewport(Output), FScreenPassTextureViewport(SceneColor), PixelShader, P);

	return MoveTemp(Output);
}

FScreenPassTexture FStylizedViewExtension::AddKuwaharaPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data)
{
	const FStylizedKuwaharaRenderParams& K = Data.Kuwahara;

	FScreenPassRenderTarget Output = FScreenPassRenderTarget::CreateFromInput(GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.Kuwahara"));

	FKuwaharaPS::FParameters* P = GraphBuilder.AllocParameters<FKuwaharaPS::FParameters>();
	P->View              = View.ViewUniformBuffer;
	P->Output            = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Output));
	P->Input             = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(SceneColor));
	P->SceneColorTexture = SceneColor.Texture;
	P->SceneColorSampler = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();
	P->RadiusX           = FMath::Clamp(K.RadiusX, 1, 10);
	P->RadiusY           = FMath::Clamp(K.RadiusY, 1, 10);
	P->bOrientToEdges    = K.bOrientToEdges ? 1u : 0u;
	P->Intensity         = Data.Weight;
	P->RenderTargets[0]  = Output.GetRenderTargetBinding();

	TShaderMapRef<FKuwaharaPS> PixelShader(GetGlobalShaderMap(View.GetFeatureLevel()));
	AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Kuwahara"), View, FScreenPassTextureViewport(Output), FScreenPassTextureViewport(SceneColor), PixelShader, P);

	return MoveTemp(Output);
}

FScreenPassTexture FStylizedViewExtension::AddPaintedShadowsPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FScreenPassTexture& LightSource, const FStylizedPostFXBlendData& Data)
{
	const FStylizedPaintedShadowsRenderParams& S = Data.PaintedShadows;

	FScreenPassRenderTarget Output = FScreenPassRenderTarget::CreateFromInput(GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.PaintedShadows"));

	FRHITexture* ShadowRHI = S.ShadowTexture ? S.ShadowTexture->TextureRHI.GetReference() : nullptr;
	FRHITexture* MidRHI    = S.MidTexture    ? S.MidTexture->TextureRHI.GetReference()    : nullptr;

	FPaintedShadowsPS::FParameters* P = GraphBuilder.AllocParameters<FPaintedShadowsPS::FParameters>();
	P->View                = View.ViewUniformBuffer;
	P->SceneTexturesStruct = Inputs.SceneTextures.SceneTextures;
	P->Output              = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Output));
	P->Input               = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(SceneColor));
	P->SceneColorTexture   = SceneColor.Texture;
	P->LightSourceTexture  = LightSource.Texture;
	P->SceneColorSampler   = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();

	P->ShadowTexture     = ShadowRHI ? ShadowRHI : GWhiteTexture->TextureRHI.GetReference();
	P->MidTexture        = MidRHI    ? MidRHI    : GWhiteTexture->TextureRHI.GetReference();
	P->ZoneSampler       = TStaticSamplerState<SF_Trilinear, AM_Wrap, AM_Wrap>::GetRHI();
	P->bHasShadowTexture = ShadowRHI ? (IsSingleChannel(ShadowRHI) ? 2u : 1u) : 0u;
	P->bHasMidTexture    = MidRHI    ? (IsSingleChannel(MidRHI)    ? 2u : 1u) : 0u;

	P->LightScale            = FMath::Max(S.LightScale, 0.f);
	P->LightContrast         = FMath::Max(S.LightContrast, 0.1f);
	P->AOStrength            = FMath::Clamp(S.AOStrength, 0.f, 1.f);
	P->AOContrast            = FMath::Max(S.AOContrast, 0.1f);
	P->ShadowThreshold       = S.ShadowThreshold;
	P->ShadowSoftness        = FMath::Max(S.ShadowSoftness, 0.001f);
	P->LightThreshold        = S.LightThreshold;
	P->LightSoftness         = FMath::Max(S.LightSoftness, 0.001f);
	P->EdgeBreakup           = S.EdgeBreakup;
	P->ShadowColor           = FVector3f(S.ShadowColor.R, S.ShadowColor.G, S.ShadowColor.B);
	P->MidColor              = FVector3f(S.MidColor.R, S.MidColor.G, S.MidColor.B);
	P->ShadowTextureStrength = FMath::Clamp(S.ShadowTextureStrength, 0.f, 1.f);
	P->MidTextureStrength    = FMath::Clamp(S.MidTextureStrength, 0.f, 1.f);
	P->bWorldSpace           = S.bWorldSpace ? 1u : 0u;
	P->ScreenScale           = FMath::Max(S.ScreenScale, 0.01f);
	P->WorldSize             = FMath::Max(S.WorldSize, 1.f);
	P->Intensity             = Data.Weight;
	P->bDebugZones           = S.bDebugZones ? 1u : 0u;
	P->bOverlayTextures      = S.bOverlayTextures ? 1u : 0u;
	P->RenderTargets[0]      = Output.GetRenderTargetBinding();

	TShaderMapRef<FPaintedShadowsPS> PixelShader(GetGlobalShaderMap(View.GetFeatureLevel()));
	AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Painted Shadows"), View, FScreenPassTextureViewport(Output), FScreenPassTextureViewport(SceneColor), PixelShader, P);

	return MoveTemp(Output);
}

FScreenPassTexture FStylizedViewExtension::AddOverlayPasses(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, FScreenPassTexture SceneColor, const FStylizedPostFXBlendData& Data, FRDGTextureRef MotionMask)
{
	TShaderMapRef<FOverlayPS> PixelShader(GetGlobalShaderMap(View.GetFeatureLevel()));

	for (int32 i = 0; i < FMath::Min(Data.Overlay.NumLayers, FStylizedOverlayRenderParams::MaxLayers); ++i)
	{
		const FStylizedOverlayLayerParams& L = Data.Overlay.Layers[i];
		FRHITexture* LayerRHI = L.Texture ? L.Texture->TextureRHI.GetReference() : nullptr;
		if (!LayerRHI)
		{
			continue;
		}

		FScreenPassRenderTarget Output = FScreenPassRenderTarget::CreateFromInput(GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.Overlay"));

		FOverlayPS::FParameters* P = GraphBuilder.AllocParameters<FOverlayPS::FParameters>();
		P->View                = View.ViewUniformBuffer;
		P->SceneTexturesStruct = Inputs.SceneTextures.SceneTextures;
		P->Output              = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Output));
		P->Input               = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(SceneColor));
		P->SceneColorTexture   = SceneColor.Texture;
		P->SceneColorSampler   = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();
		P->LayerTexture        = LayerRHI;
		P->LayerSampler        = TStaticSamplerState<SF_Trilinear, AM_Wrap, AM_Wrap>::GetRHI();
		P->MotionMaskTexture   = MotionMask ? MotionMask : GSystemTextures.GetBlackDummy(GraphBuilder);
		P->MotionMaskSampler   = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp>::GetRHI();
		P->bMotionEnabled      = MotionMask ? 1u : 0u;

		P->Channel       = IsSingleChannel(LayerRHI) ? 1u : L.Channel;   // одноканальная — всегда R
		P->bWorldSpace   = L.bWorldSpace ? 1u : 0u;
		P->ScreenScale   = FMath::Max(L.ScreenScale, 0.01f);
		P->WorldSize     = FMath::Max(L.WorldSize, 1.f);
		P->WorldContrast = FMath::Max(L.WorldContrast, 1.f);
		P->LayerPower    = FMath::Max(L.Power, 0.01f);
		P->LayerContrast = L.Contrast;
		P->Tint          = FVector3f(L.Tint.R, L.Tint.G, L.Tint.B);
		P->BlendMode     = L.BlendMode;
		P->Opacity       = FMath::Clamp(L.Opacity, 0.f, 1.f) * Data.Weight;
		P->bDistanceFade = L.bDistanceFade ? 1u : 0u;
		P->FadeMinDist   = L.MinDist;
		P->FadeMaxDist   = L.MaxDist;
		P->MotionFade    = L.MotionFade;
		P->RenderTargets[0] = Output.GetRenderTargetBinding();

		AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Overlay %d", i), View, FScreenPassTextureViewport(Output), FScreenPassTextureViewport(SceneColor), PixelShader, P);
		SceneColor = MoveTemp(Output);
	}

	return SceneColor;
}

FScreenPassTexture FStylizedViewExtension::AddHatchingPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FScreenPassTexture& LightSource, const FStylizedPostFXBlendData& Data, FRDGTextureRef MotionMask)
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
	P->LightSourceTexture = LightSource.Texture;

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

FScreenPassTexture FStylizedViewExtension::PostFX_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs)
{
	FScreenPassTexture SceneColor = FScreenPassTexture::CopyFromSlice(GraphBuilder, Inputs.GetInput(EPostProcessMaterialInput::SceneColor));
	const FScreenPassTexture Original = SceneColor;   // нетронутая картинка (для краёв outline по цвету)

	const FStylizedPostFXBlendData* Data = FindBlendData(View);
	const bool bCanRun = Data && SceneColor.IsValid() && Inputs.SceneTextures.SceneTextures;

	if (bCanRun && Data->CellShader.bEnabled)
	{
		SceneColor = AddCellShaderPass(GraphBuilder, View, Inputs, SceneColor, *Data);
	}

	// Штриховка берёт свет отсюда: после cell shader свет уже разбит на полосы,
	// поэтому границы слоёв штриховки ложатся на границы полос
	const FScreenPassTexture LightSource = SceneColor;

	if (bCanRun && Data->Kuwahara.bEnabled)
	{
		SceneColor = AddKuwaharaPass(GraphBuilder, View, SceneColor, *Data);
	}

	if (bCanRun && Data->PaintedShadows.bEnabled)
	{
		SceneColor = AddPaintedShadowsPass(GraphBuilder, View, Inputs, SceneColor, LightSource, *Data);
	}

	// Маска движения считается один раз на кадр и отдаётся всем, кому нужна
	bool bNeedMotion = bCanRun && Data->Hatching.bEnabled;
	if (bCanRun)
	{
		for (int32 i = 0; i < FMath::Min(Data->Overlay.NumLayers, FStylizedOverlayRenderParams::MaxLayers); ++i)
		{
			bNeedMotion |= Data->Overlay.Layers[i].MotionFade > 0.f;
		}
	}
	FRDGTextureRef MotionMask = bNeedMotion ? AddMotionMaskPass(GraphBuilder, View, Inputs, SceneColor, *Data) : nullptr;

	if (bCanRun && Data->Overlay.NumLayers > 0)
	{
		SceneColor = AddOverlayPasses(GraphBuilder, View, Inputs, SceneColor, *Data, MotionMask);
	}

	if (bCanRun && Data->Hatching.bEnabled)
	{
		SceneColor = AddHatchingPass(GraphBuilder, View, Inputs, SceneColor, LightSource, *Data, MotionMask);
	}

	if (bCanRun && Data->Outline.bEnabled)
	{
		SceneColor = AddOutlinePasses(GraphBuilder, View, Inputs, SceneColor, Original, *Data);
	}

	if (bCanRun && Data->FogOfWar.bEnabled)
	{
		SceneColor = AddFogOfWarPass(GraphBuilder, View, Inputs, SceneColor, *Data);
	}

	if (Inputs.OverrideOutput.IsValid())
	{
		AddDrawTexturePass(GraphBuilder, View, SceneColor, Inputs.OverrideOutput);
		return Inputs.OverrideOutput;
	}
	return SceneColor;
}

FScreenPassTexture FStylizedViewExtension::AddFogOfWarPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data)
{
	const FStylizedFogOfWarRenderParams& F = Data.FogOfWar;
	FRHITexture* RevealRHI = F.RevealTexture ? F.RevealTexture->TextureRHI.GetReference() : nullptr;
	if (!RevealRHI)
	{
		return SceneColor;
	}
	FRHITexture* EdgeRHI = F.EdgeTexture ? F.EdgeTexture->TextureRHI.GetReference() : nullptr;

	FScreenPassRenderTarget Output = FScreenPassRenderTarget::CreateFromInput(GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.FogOfWar"));

	FFogOfWarPS::FParameters* P = GraphBuilder.AllocParameters<FFogOfWarPS::FParameters>();
	P->View                = View.ViewUniformBuffer;
	P->SceneTexturesStruct = Inputs.SceneTextures.SceneTextures;
	P->Output              = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Output));
	P->Input               = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(SceneColor));
	P->SceneColorTexture   = SceneColor.Texture;
	P->SceneColorSampler   = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();

	P->RevealTexture   = RevealRHI;
	P->RevealSampler   = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp>::GetRHI();
	P->RevealChannel   = IsSingleChannel(RevealRHI) ? 0u : F.RevealChannel;
	P->EdgeTexture     = EdgeRHI ? EdgeRHI : GWhiteTexture->TextureRHI.GetReference();
	P->EdgeSampler     = TStaticSamplerState<SF_Trilinear, AM_Wrap, AM_Wrap>::GetRHI();
	P->bHasEdgeTexture = EdgeRHI ? 1u : 0u;
	P->EdgeChannel     = IsSingleChannel(EdgeRHI) ? 0u : F.EdgeChannel;
	P->EdgeTextureSize = FMath::Max(F.EdgeTextureSize, 1.f);

	P->WorldCenter        = F.WorldCenter;
	P->WorldSize          = FMath::Max(F.WorldSize, 1.f);
	P->TransitionScale    = F.TransitionScale;
	P->EdgeContrast       = FMath::Max(F.EdgeContrast, 0.f);
	P->RevealedBrightness = FMath::Max(F.RevealedBrightness, 0.f);
	P->FogColor           = FVector3f(F.FogColor.R, F.FogColor.G, F.FogColor.B);
	P->FogOpacity         = FMath::Clamp(F.FogOpacity, 0.f, 1.f);
	P->Intensity          = Data.Weight;
	P->RenderTargets[0]   = Output.GetRenderTargetBinding();

	TShaderMapRef<FFogOfWarPS> PixelShader(GetGlobalShaderMap(View.GetFeatureLevel()));
	AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Fog Of War"), View, FScreenPassTextureViewport(Output), FScreenPassTextureViewport(SceneColor), PixelShader, P);

	return MoveTemp(Output);
}

FScreenPassTexture FStylizedViewExtension::AddOutlinePasses(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FScreenPassTexture& Original, const FStylizedPostFXBlendData& InData)
{
	const FStylizedPostFXBlendData* Data = &InData;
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
		P->Input                = GetScreenPassTextureViewportParameters(FScreenPassTextureViewport(Original));
		P->SceneColorTexture    = Original.Texture;
		P->SceneColorSampler    = TStaticSamplerState<SF_Point, AM_Clamp, AM_Clamp>::GetRHI();
		P->KernelSizeMin        = O.KernelSizeMin;
		P->KernelSizeMax        = O.KernelSizeMax;
		P->DepthThresholdStart  = O.DepthThresholdStart;
		P->DepthThresholdEnd    = O.DepthThresholdEnd;
		P->NormalThresholdStart = O.NormalThresholdStart;
		P->NormalThresholdEnd   = O.NormalThresholdEnd;
		P->ColorThresholdStart  = O.ColorThresholdStart;
		P->ColorThresholdEnd    = O.ColorThresholdEnd;
		P->bUseNormal           = O.bUseNormal ? 1u : 0u;
		P->bUseDepth            = O.bUseDepth  ? 1u : 0u;
		P->bUseColor            = O.bUseColor  ? 1u : 0u;
		P->ColorSource          = O.ColorSource;
		P->DepthFarScale        = FMath::Max(O.DepthFarScale,  0.1f);
		P->NormalFarScale       = FMath::Max(O.NormalFarScale, 0.1f);
		P->ColorFarScale        = FMath::Max(O.ColorFarScale,  0.1f);
		P->bLogDistanceBlend    = O.bLogDistanceBlend ? 1u : 0u;
		P->OutlineMinDist       = O.MinDist;
		P->OutlineMaxDist       = O.MaxDist;
		P->Intensity            = Data->Weight;
		P->IgnoredStencil       = O.IgnoredStencilValue;
		P->bSkipFoliage         = O.bSkipFoliage ? 1u : 0u;
		P->RenderTargets[0]     = MaskTarget.GetRenderTargetBinding();

		TShaderMapRef<FOutlineMaskPS> PixelShader(ShaderMap);
		AddDrawScreenPass(GraphBuilder, RDG_EVENT_NAME("Stylized Outline Mask"), View, FScreenPassTextureViewport(MaskTarget), FScreenPassTextureViewport(SceneColor), PixelShader, P);
	}

	FScreenPassRenderTarget Output = FScreenPassRenderTarget::CreateFromInput(
		GraphBuilder, SceneColor, View.GetOverwriteLoadAction(), TEXT("Stylized.Outline"));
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
