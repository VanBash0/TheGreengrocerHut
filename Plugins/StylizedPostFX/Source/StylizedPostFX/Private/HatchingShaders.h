#pragma once

#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "ScreenPass.h"
#include "SceneTexturesConfig.h"

class FHatchingPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FHatchingPS);
	SHADER_USE_PARAMETER_STRUCT(FHatchingPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, LightSourceTexture)

		SHADER_PARAMETER_TEXTURE(Texture2D, PaperTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, PaperSampler)
		SHADER_PARAMETER(uint32, bPaperEnabled)
		SHADER_PARAMETER(float, PaperTextureSize)
		SHADER_PARAMETER(float, PaperIntensity)
		SHADER_PARAMETER(uint32, bPaperWorldSpace)
		SHADER_PARAMETER(float, PaperScreenScale)
		SHADER_PARAMETER(float, PaperThicknessAmount)
		SHADER_PARAMETER(float, PaperBackgroundOpacity)

		SHADER_PARAMETER_ARRAY(FVector4f, LayerMask, [4])     // x=MinLightness y=MaxLightness z=Enabled w=Opacity
		SHADER_PARAMETER_ARRAY(FVector4f, LayerLines, [4])    // x=LineCount    y=LineAngle    z=Thickness w=Softness
		SHADER_PARAMETER_ARRAY(FVector4f, LayerVoronoi, [4])  // x=Density      y=Seed         z=MaxRotation w=Skew
		SHADER_PARAMETER_ARRAY(FVector4f, LayerExtra, [4])    // x=DensityVariation y=UseAO     z,w=-

		SHADER_PARAMETER(uint32, bHardMask)
		SHADER_PARAMETER(float, ResolutionScale)
		SHADER_PARAMETER(FVector2f, HatchOffset)   // сдвиг узора, компенсирующий поворот камеры
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, MotionMaskTexture)   // R — экран, G — объекты
		SHADER_PARAMETER_SAMPLER(SamplerState, MotionMaskSampler)
		SHADER_PARAMETER(uint32, bMotionEnabled)
		SHADER_PARAMETER(float, MotionThicken)

		SHADER_PARAMETER(uint32, bWorldAligned)
		SHADER_PARAMETER(float, WorldScale)
		SHADER_PARAMETER(float, WorldProjectionContrast)
		SHADER_PARAMETER(float, TotalBlack)
		SHADER_PARAMETER(float, TotalBlackSoftness)

		SHADER_PARAMETER(float, ShadowDepthOpacity)
		SHADER_PARAMETER(float, ShadowDepthPower)
		SHADER_PARAMETER(float, ShadowDepthPaperNoise)

		SHADER_PARAMETER(float, HatchMinDist)
		SHADER_PARAMETER(float, HatchMaxDist)
		SHADER_PARAMETER(float, MinAO)
		SHADER_PARAMETER(float, MaxAO)

		SHADER_PARAMETER(FVector3f, HatchColor)
		SHADER_PARAMETER(float, HatchBrightness)
		SHADER_PARAMETER(uint32, bUseSceneColor)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};
