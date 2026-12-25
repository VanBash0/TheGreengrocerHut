#pragma once

#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "ScreenPass.h"
#include "SceneTexturesConfig.h"

class FOutlineMaskPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FOutlineMaskPS);
	SHADER_USE_PARAMETER_STRUCT(FOutlineMaskPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)

		SHADER_PARAMETER(float, KernelSizeMin)
		SHADER_PARAMETER(float, KernelSizeMax)
		SHADER_PARAMETER(float, DepthThresholdStart)
		SHADER_PARAMETER(float, DepthThresholdEnd)
		SHADER_PARAMETER(float, NormalThresholdStart)
		SHADER_PARAMETER(float, NormalThresholdEnd)
		SHADER_PARAMETER(float, ColorThresholdStart)
		SHADER_PARAMETER(float, ColorThresholdEnd)
		SHADER_PARAMETER(uint32, bUseNormal)
		SHADER_PARAMETER(uint32, bUseDepth)
		SHADER_PARAMETER(uint32, bUseColor)
		SHADER_PARAMETER(uint32, ColorSource)
		SHADER_PARAMETER(float, DepthFarScale)
		SHADER_PARAMETER(float, NormalFarScale)
		SHADER_PARAMETER(float, ColorFarScale)
		SHADER_PARAMETER(uint32, bLogDistanceBlend)
		SHADER_PARAMETER(float, OutlineMinDist)
		SHADER_PARAMETER(float, OutlineMaxDist)
		SHADER_PARAMETER(float, Intensity)
		SHADER_PARAMETER(uint32, IgnoredStencil)
		SHADER_PARAMETER(uint32, bSkipFoliage)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};

class FOutlineCompositePS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FOutlineCompositePS);
	SHADER_USE_PARAMETER_STRUCT(FOutlineCompositePS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, OutlineMaskTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, OutlineMaskSampler)
		SHADER_PARAMETER_TEXTURE(Texture2D, NoiseTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, NoiseSampler)

		SHADER_PARAMETER(FVector3f, OutlineColor)
		SHADER_PARAMETER(float, OutlineBrightness)
		SHADER_PARAMETER(uint32, bUseSceneColor)
		SHADER_PARAMETER(uint32, SceneColorSearchRadius)
		SHADER_PARAMETER(float, SceneColorDepthTolerance)
		SHADER_PARAMETER(uint32, bNoiseEnabled)
		SHADER_PARAMETER(float, NoiseTextureSize)
		SHADER_PARAMETER(float, NoiseStrength)
		SHADER_PARAMETER(float, NoiseMinDist)
		SHADER_PARAMETER(float, NoiseMaxDist)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};
