#include "StylizedPostFXSettings.h"
#include "StylizedPostFXRenderData.h"

#include "Engine/Texture2D.h"
#include "Curves/CurveLinearColor.h"
#include "SceneView.h"

namespace
{
	// Пресет контура -> посылка на render thread
	void CopyOutline(const FStylizedOutlineSettings& S, FStylizedOutlineRenderParams& O)
	{
		O.bEnabled                 = true;   // включён, раз пресет выбран
		O.KernelSizeMin            = S.KernelSizeMin;
		O.KernelSizeMax            = S.KernelSizeMax;
		O.DepthThresholdStart      = S.DepthThresholdStart;
		O.DepthThresholdEnd        = S.DepthThresholdEnd;
		O.NormalThresholdStart     = S.NormalThresholdStart;
		O.NormalThresholdEnd       = S.NormalThresholdEnd;
		O.ColorThresholdStart      = S.ColorThresholdStart;
		O.ColorThresholdEnd        = S.ColorThresholdEnd;
		O.bUseNormal               = S.bUseNormal;
		O.bUseDepth                = S.bUseDepth;
		O.bUseColor                = S.bUseColor;
		O.ColorSource              = (uint8)S.ColorSource;
		O.bLogDistanceBlend        = S.bLogDistanceBlend;
		O.DepthFarScale            = S.DepthFarScale;
		O.NormalFarScale           = S.NormalFarScale;
		O.ColorFarScale            = S.ColorFarScale;
		O.MinDist                  = S.MinDist;
		O.MaxDist                  = S.MaxDist;
		O.IgnoredStencilValue      = (uint32)FMath::Clamp(S.IgnoredStencilValue, 0, 255);
		O.bSkipFoliage             = S.bSkipFoliage;
		O.Color                    = S.Color;
		O.Brightness               = S.Brightness;
		O.bUseSceneColor           = S.bUseSceneColor;
		O.SceneColorSearchRadius   = (uint32)FMath::Clamp(S.SceneColorSearchRadius, 1, 8);
		O.SceneColorDepthTolerance = FMath::Max(S.SceneColorDepthTolerance, 0.f);
		O.bNoiseEnabled            = S.bNoiseEnabled;
		O.NoiseTexture             = S.NoiseTexture ? S.NoiseTexture->GetResource() : nullptr;
		O.NoiseTextureSize         = S.NoiseTextureSize;
		O.NoiseStrength            = S.NoiseStrength;
		O.NoiseMinDist             = S.NoiseMinDist;
		O.NoiseMaxDist             = S.NoiseMaxDist;
	}

	// Пресет cell shader -> посылка на render thread
	void CopyCellShader(const FStylizedCellShaderSettings& S, FStylizedCellShaderRenderParams& C)
	{
		C.bEnabled          = true;
		C.ColorCount        = S.ColorCount;
		C.SmoothGradient    = S.SmoothGradient;
		C.SmoothStepPower   = S.SmoothStepPower;
		C.QuantizeAmount    = S.QuantizeAmount;
		C.MetallicStepScale = S.MetallicStepScale;
		C.ChromaticEffect   = S.ChromaticEffect;
		C.MinDist           = S.MinDist;
		C.MaxDist           = S.MaxDist;

		// Кривую считаем тут, на game thread: render thread не должен трогать UObject.
		// 64 точки на кадр — копейки, зато правки кривой видны сразу.
		C.bHasCurve = S.CellCurve != nullptr;
		if (C.bHasCurve)
		{
			const int32 N = FStylizedCellShaderRenderParams::CurveSamples;
			for (int32 i = 0; i < N; ++i)
			{
				const FLinearColor V = S.CellCurve->GetLinearColorValue((float)i / (N - 1));
				C.Curve[i] = FVector4f(V.R, V.G, V.B, V.A);
			}
		}
	}

	// Нарисованные тени -> посылка на render thread
	void CopyPaintedShadows(const FStylizedPaintedShadowSettings& S, FStylizedPaintedShadowsRenderParams& D)
	{
		D.bEnabled              = true;
		D.LightScale            = S.LightScale;
		D.LightContrast         = S.LightContrast;
		D.AOStrength            = S.AOStrength;
		D.AOContrast            = S.AOContrast;
		D.ShadowThreshold       = S.ShadowThreshold;
		D.ShadowSoftness        = S.ShadowSoftness;
		D.LightThreshold        = S.LightThreshold;
		D.LightSoftness         = S.LightSoftness;
		D.EdgeBreakup           = S.EdgeBreakup;
		D.ShadowTexture         = S.ShadowTexture ? S.ShadowTexture->GetResource() : nullptr;
		D.MidTexture            = S.MidTexture ? S.MidTexture->GetResource() : nullptr;
		D.ShadowColor           = S.ShadowColor;
		D.MidColor              = S.MidColor;
		D.ShadowTextureStrength = S.ShadowTextureStrength;
		D.MidTextureStrength    = S.MidTextureStrength;
		D.bWorldSpace           = S.bWorldSpace;
		D.ScreenScale           = S.ScreenScale;
		D.WorldSize             = S.WorldSize;
		D.bDebugZones           = S.bDebugZones;
		D.bOverlayTextures      = S.bGreyIsNeutral;
	}

	// Туман войны -> посылка на render thread (без карты раскрытия эффект выключен)
	void CopyFogOfWar(const FStylizedFogOfWarSettings& S, FStylizedFogOfWarRenderParams& D)
	{
		D.RevealTexture = S.RevealTexture ? S.RevealTexture->GetResource() : nullptr;
		D.bEnabled      = D.RevealTexture != nullptr;
		D.RevealChannel = (uint32)S.RevealChannel;
		D.EdgeTexture   = S.EdgeTexture ? S.EdgeTexture->GetResource() : nullptr;
		D.EdgeChannel   = (uint32)S.EdgeChannel;
		D.EdgeTextureSize    = S.EdgeTextureSize;
		D.WorldCenter        = FVector2f(S.WorldCenter);
		D.WorldSize          = S.WorldSize;
		D.TransitionScale    = S.TransitionScale;
		D.EdgeContrast       = S.EdgeContrast;
		D.RevealedBrightness = S.RevealedBrightness;
		D.FogColor           = S.FogColor;
		D.FogOpacity         = S.FogOpacity;
	}

	// Слои наложения -> посылка на render thread (пустые и выключенные пропускаем)
	void CopyOverlay(const UStylizedOverlayPreset& Preset, FStylizedOverlayRenderParams& O)
	{
		O.NumLayers = 0;
		for (const FStylizedOverlayLayer& L : Preset.Layers)
		{
			if (O.NumLayers >= FStylizedOverlayRenderParams::MaxLayers)
			{
				break;
			}
			FTextureResource* Resource = L.Texture ? L.Texture->GetResource() : nullptr;
			if (!L.bEnabled || !Resource || L.Opacity <= 0.f)
			{
				continue;
			}

			FStylizedOverlayLayerParams& D = O.Layers[O.NumLayers++];
			D.Texture       = Resource;
			D.Channel       = (uint32)L.Channel;
			D.bWorldSpace   = L.bWorldSpace;
			D.ScreenScale   = L.ScreenScale;
			D.WorldSize     = L.WorldSize;
			D.WorldContrast = L.WorldContrast;
			D.Power         = L.Power;
			D.Contrast      = L.Contrast;
			D.Tint          = L.Tint;
			D.BlendMode     = (uint32)L.BlendMode;
			D.Opacity       = L.Opacity;
			D.bDistanceFade = L.bDistanceFade;
			D.MinDist       = L.MinDist;
			D.MaxDist       = L.MaxDist;
			D.MotionFade    = L.MotionFade;
		}
	}

	// Пресет штриховки -> посылка на render thread
	void CopyHatching(const FStylizedHatchingSettings& HS, FStylizedHatchingRenderParams& H)
	{
		H.bEnabled               = true;   // включён, раз пресет выбран
		H.MinDist                = HS.MinDist;
		H.MaxDist                = HS.MaxDist;
		H.MinAO                  = HS.MinAO;
		H.MaxAO                  = HS.MaxAO;
		H.PaperTexture           = HS.PaperTexture ? HS.PaperTexture->GetResource() : nullptr;
		H.PaperTextureSize       = HS.PaperTextureSize;
		H.PaperIntensity         = HS.PaperIntensity;
		H.Color                  = HS.Color;
		H.Brightness             = HS.Brightness;
		H.bUseSceneColor         = HS.bUseSceneColor;

		H.bHardMask              = HS.bHardMask;
		H.bLockToCameraRotation  = HS.bLockToCameraRotation;
		H.bWorldAligned          = HS.bWorldAligned;
		H.WorldScale             = HS.WorldScale;
		H.WorldProjectionContrast= HS.WorldProjectionContrast;
		H.TotalBlack             = HS.TotalBlack;
		H.TotalBlackSoftness     = HS.TotalBlackSoftness;
		H.MotionThicken          = HS.MotionThicken;

		H.bScaleWithResolution   = HS.bScaleWithResolution;
		H.ReferenceHeight        = HS.ReferenceHeight;
		H.bPaperWorldSpace       = HS.bPaperWorldSpace;
		H.PaperScreenScale       = HS.PaperScreenScale;
		H.PaperThicknessAmount   = HS.PaperThicknessAmount;
		H.PaperBackgroundOpacity = HS.PaperBackgroundOpacity;
		H.ShadowDepthOpacity     = HS.ShadowDepthOpacity;
		H.ShadowDepthPower       = HS.ShadowDepthPower;
		H.ShadowDepthPaperNoise  = HS.ShadowDepthPaperNoise;

		for (int32 i = 0; i < 4; ++i)
		{
			const FStylizedHatchingLayer& Src = HS.Layers[i];
			FStylizedHatchingLayerParams& Dst = H.Layers[i];

			Dst.bEnabled               = Src.bEnabled;
			Dst.MinLightness           = Src.MinLightness;
			Dst.MaxLightness           = Src.MaxLightness;
			Dst.LineCount              = (float)Src.LineCount;
			Dst.LineAngle              = Src.LineAngle;
			Dst.LineThickness          = Src.LineThickness;
			Dst.LineSoftness           = Src.LineSoftness;
			Dst.LineOpacity            = Src.LineOpacity;
			Dst.VoronoiDensity         = Src.VoronoiDensity;
			Dst.VoronoiRandomSeed      = Src.VoronoiRandomSeed;
			Dst.VoronoiMaxLineRotation = Src.VoronoiMaxLineRotation;
			Dst.VoronoiSkew            = Src.VoronoiSkew;
			Dst.LineDensityVariation   = Src.LineDensityVariation;
			Dst.bUseAO                 = Src.bUseAO;
		}
	}
}

void UStylizedPostFXSettings::OverrideBlendableSettings(FSceneView& View, float Weight) const
{
	FStylizedPostFXBlendData Data;
	Data.Weight = Weight;

	// Пустое поле пресета = эффект выключен (bEnabled в RenderData остаётся false по умолчанию)
	if (CellShader)
	{
		CopyCellShader(CellShader->Settings, Data.CellShader);
	}
	if (Kuwahara)
	{
		Data.Kuwahara.bEnabled       = true;
		Data.Kuwahara.RadiusX        = Kuwahara->Settings.RadiusX;
		Data.Kuwahara.RadiusY        = Kuwahara->Settings.RadiusY;
		Data.Kuwahara.bOrientToEdges = Kuwahara->Settings.bOrientToEdges;
	}
	if (PaintedShadows)
	{
		CopyPaintedShadows(PaintedShadows->Settings, Data.PaintedShadows);
	}
	if (FogOfWar)
	{
		CopyFogOfWar(FogOfWar->Settings, Data.FogOfWar);
	}
	if (Overlay)
	{
		CopyOverlay(*Overlay, Data.Overlay);
	}
	if (Outline)
	{
		CopyOutline(Outline->Settings, Data.Outline);
	}
	if (Hatching)
	{
		CopyHatching(Hatching->Settings, Data.Hatching);
	}

	Data.Motion.bEnabled  = Motion.bEnabled;
	Data.Motion.MinSpeed  = Motion.MinSpeed;
	Data.Motion.MaxSpeed  = FMath::Max(Motion.MaxSpeed, Motion.MinSpeed + 0.001f);
	Data.Motion.RiseSpeed = Motion.RiseSpeed;
	Data.Motion.FallSpeed = Motion.FallSpeed;

	View.FinalPostProcessSettings.BlendableManager.PushBlendableData(Weight, Data);
}
