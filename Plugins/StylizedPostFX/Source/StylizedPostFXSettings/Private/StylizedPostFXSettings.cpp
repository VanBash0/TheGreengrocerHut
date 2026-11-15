#include "StylizedPostFXSettings.h"
#include "StylizedPostFXRenderData.h"

#include "Engine/Texture2D.h"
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
