#pragma once

#include "CoreMinimal.h"

class FTextureResource;

struct FStylizedOutlineRenderParams
{
	bool  bEnabled = false;

	float KernelSizeMin = 1.9f;
	float KernelSizeMax = 4.0f;
	float DepthThresholdStart  = 0.5f;
	float DepthThresholdEnd    = 0.1472f;
	float NormalThresholdStart = 0.5f;
	float NormalThresholdEnd   = 0.194f;
	float ColorThresholdStart  = 0.1f;
	float ColorThresholdEnd    = 0.03f;

	bool bUseNormal = true;
	bool bUseDepth  = true;
	bool bUseColor  = false;
	uint8 ColorSource = 0;   // 0 — BaseColor, 1 — SceneColor

	bool  bLogDistanceBlend = false;
	float DepthFarScale  = 1.f;
	float NormalFarScale = 1.f;
	float ColorFarScale  = 1.f;

	float MinDist = 500.f;
	float MaxDist = 3000.f;

	uint32 IgnoredStencilValue = 69;
	bool bSkipFoliage = true;

	FLinearColor Color = FLinearColor::Black;
	float Brightness = 1.f;
	bool  bUseSceneColor = true;
	uint32 SceneColorSearchRadius = 3;
	float  SceneColorDepthTolerance = 0.05f;

	bool  bNoiseEnabled = false;
	FTextureResource* NoiseTexture = nullptr;
	float NoiseTextureSize = 75.f;
	float NoiseStrength = 0.001f;
	float NoiseMinDist = 0.f;
	float NoiseMaxDist = 1000.f;
};

struct FStylizedHatchingLayerParams
{
	bool bEnabled = true;

	float MinLightness = 0.0f;
	float MaxLightness = 0.1f;

	float LineCount = 200.0f;
	float LineAngle = 0.0f;
	float LineThickness = 0.1f;
	float LineSoftness = 0.3f;
	float LineOpacity = 0.8f;

	float VoronoiDensity = 0.0f;
	float VoronoiRandomSeed = 0.0f;
	float VoronoiMaxLineRotation = 0.0f;
	float VoronoiSkew = 2.0f;
	float LineDensityVariation = 0.1f;
	bool  bUseAO = true;
};

struct FStylizedHatchingRenderParams
{
	bool bEnabled = false;   // true только если в итоговом ассете выбран пресет штриховки

	FStylizedHatchingLayerParams Layers[4];

	bool  bHardMask = false;
	bool  bLockToCameraRotation = true;
	bool  bWorldAligned = false;
	float WorldScale = 1000.f;
	float WorldProjectionContrast = 50.f;
	float TotalBlack = 0.f;
	float TotalBlackSoftness = 0.01f;
	float MotionThicken = 1.f;
	bool  bScaleWithResolution = true;
	float ReferenceHeight = 1080.f;

	bool  bPaperWorldSpace = false;
	float PaperScreenScale = 2.0f;
	float PaperThicknessAmount = 0.15f;
	float PaperBackgroundOpacity = 0.0f;

	float ShadowDepthOpacity = 0.3f;
	float ShadowDepthPower = 1.5f;
	float ShadowDepthPaperNoise = 0.2f;

	float MinDist = 500.f;
	float MaxDist = 3000.f;

	float MinAO = 0.2f;
	float MaxAO = 0.5f;

	FTextureResource* PaperTexture = nullptr;

	float PaperTextureSize = 10.0f;
	float PaperIntensity = 2.0f;

	FLinearColor Color = FLinearColor::Black;
	float Brightness = 1.0f;
	bool bUseSceneColor = false;
};

struct FStylizedCellShaderRenderParams
{
	bool  bEnabled = false;

	float ColorCount        = 12.f;
	float SmoothGradient    = 1.f;
	float SmoothStepPower   = 0.25f;
	float MetallicStepScale = 0.365f;
	float QuantizeAmount    = 0.75f;
	float ChromaticEffect   = 0.f;
	float MinDist = 500.f;
	float MaxDist = 3000.f;

	// Кривая CellCurve, заранее посчитанная в CurveSamples точках (t = 0..1)
	static constexpr int32 CurveSamples = 64;
	bool      bHasCurve = false;
	FVector4f Curve[CurveSamples];
};

struct FStylizedPaintedShadowsRenderParams
{
	bool bEnabled = false;

	float LightScale     = 1.f;
	float LightContrast  = 1.f;
	float AOStrength     = 0.5f;
	float AOContrast     = 2.f;
	float ShadowThreshold = 0.35f;
	float ShadowSoftness  = 0.1f;
	float LightThreshold  = 0.75f;
	float LightSoftness   = 0.1f;
	float EdgeBreakup     = 0.3f;

	FTextureResource* ShadowTexture = nullptr;
	FTextureResource* MidTexture    = nullptr;
	FLinearColor ShadowColor = FLinearColor::White;
	FLinearColor MidColor    = FLinearColor::White;
	bool  bOverlayTextures   = true;
	float ShadowTextureStrength = 1.f;
	float MidTextureStrength    = 0.5f;

	bool  bWorldSpace = false;
	float ScreenScale = 1.f;
	float WorldSize   = 200.f;
	bool  bDebugZones = false;
};

struct FStylizedFogOfWarRenderParams
{
	bool bEnabled = false;

	FTextureResource* RevealTexture = nullptr;
	uint32 RevealChannel = 0;
	FTextureResource* EdgeTexture = nullptr;
	uint32 EdgeChannel = 1;
	float  EdgeTextureSize = 237.f;

	FVector2f WorldCenter = FVector2f::ZeroVector;
	float WorldSize          = 5000.f;
	float TransitionScale    = 1.2f;
	float EdgeContrast       = 0.f;
	float RevealedBrightness = 4.f;
	FLinearColor FogColor    = FLinearColor::Black;
	float FogOpacity         = 1.f;
};

struct FStylizedOverlayLayerParams
{
	FTextureResource* Texture = nullptr;   // nullptr — слой пропускается
	uint32 Channel     = 1;
	bool   bWorldSpace = false;
	float  ScreenScale = 1.f;
	float  WorldSize   = 200.f;
	float  WorldContrast = 4.f;
	float  Power       = 1.f;
	float  Contrast    = 1.f;
	FLinearColor Tint  = FLinearColor::White;
	uint32 BlendMode   = 0;
	float  Opacity     = 0.3f;
	bool   bDistanceFade = false;
	float  MinDist     = 500.f;
	float  MaxDist     = 3000.f;
	float  MotionFade  = 0.f;
};

struct FStylizedOverlayRenderParams
{
	// Данные копируются memcpy (BlendableManager), поэтому фиксированный массив, а не TArray
	static constexpr int32 MaxLayers = 8;
	int32 NumLayers = 0;
	FStylizedOverlayLayerParams Layers[MaxLayers];
};

struct FStylizedKuwaharaRenderParams
{
	bool  bEnabled = false;
	int32 RadiusX = 3;
	int32 RadiusY = 5;
	bool  bOrientToEdges = true;
};

struct FStylizedMotionRenderParams
{
	bool  bEnabled  = false;
	float MinSpeed  = 0.05f;
	float MaxSpeed  = 0.5f;
	float RiseSpeed = 12.f;
	float FallSpeed = 3.f;
};

struct FStylizedPostFXBlendData
{
	static FName GetFName()
	{
		static const FName Name(TEXT("StylizedPostFXBlendData"));
		return Name;
	}

	float Weight = 0.0f;

	FStylizedCellShaderRenderParams CellShader;
	FStylizedKuwaharaRenderParams Kuwahara;
	FStylizedPaintedShadowsRenderParams PaintedShadows;
	FStylizedOverlayRenderParams Overlay;
	FStylizedFogOfWarRenderParams FogOfWar;
	FStylizedOutlineRenderParams Outline;
	FStylizedHatchingRenderParams Hatching;
	FStylizedMotionRenderParams Motion;
};
