#pragma once

#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "ScreenPass.h"
#include "SceneTexturesConfig.h"

// Общая маска движения (R — экран, G — объекты), плавная во времени
class FMotionMaskPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FMotionMaskPS);
	SHADER_USE_PARAMETER_STRUCT(FMotionMaskPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, HistoryTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, HistorySampler)
		SHADER_PARAMETER(uint32, bHasHistory)

		SHADER_PARAMETER(float, MinSpeed)
		SHADER_PARAMETER(float, MaxSpeed)
		SHADER_PARAMETER(float, RiseSpeed)
		SHADER_PARAMETER(float, FallSpeed)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};
