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

	FStylizedOutlineRenderParams Outline;
	FStylizedHatchingRenderParams Hatching;
	FStylizedMotionRenderParams Motion;
};
