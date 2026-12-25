#pragma once

#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "ScreenPass.h"
#include "SceneTexturesConfig.h"

// Cell shader (бывший CellShader_Physics)
class FCellShaderPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FCellShaderPS);
	SHADER_USE_PARAMETER_STRUCT(FCellShaderPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)

		SHADER_PARAMETER(float, ColorCount)
		SHADER_PARAMETER(float, SmoothGradient)
		SHADER_PARAMETER(float, SmoothStepPower)
		SHADER_PARAMETER(float, MetallicStepScale)
		SHADER_PARAMETER(float, QuantizeAmount)
		SHADER_PARAMETER(float, ChromaticEffect)
		SHADER_PARAMETER(float, CellMinDist)
		SHADER_PARAMETER(float, CellMaxDist)
		SHADER_PARAMETER(float, Intensity)
		SHADER_PARAMETER(uint32, bHasCurve)
		SHADER_PARAMETER_ARRAY(FVector4f, CellCurve, [64])   // = FStylizedCellShaderRenderParams::CurveSamples

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};

// Kuwahara (анизотропный)
class FKuwaharaPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FKuwaharaPS);
	SHADER_USE_PARAMETER_STRUCT(FKuwaharaPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)

		SHADER_PARAMETER(int32, RadiusX)
		SHADER_PARAMETER(int32, RadiusY)
		SHADER_PARAMETER(uint32, bOrientToEdges)
		SHADER_PARAMETER(float, Intensity)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};

// Слой наложения (зерно, холст, разводы). Один проход на слой.
class FOverlayPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FOverlayPS);
	SHADER_USE_PARAMETER_STRUCT(FOverlayPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)
		SHADER_PARAMETER_TEXTURE(Texture2D, LayerTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, LayerSampler)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, MotionMaskTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, MotionMaskSampler)
		SHADER_PARAMETER(uint32, bMotionEnabled)

		SHADER_PARAMETER(uint32, Channel)
		SHADER_PARAMETER(uint32, bWorldSpace)
		SHADER_PARAMETER(float, ScreenScale)
		SHADER_PARAMETER(float, WorldSize)
		SHADER_PARAMETER(float, WorldContrast)
		SHADER_PARAMETER(float, LayerPower)
		SHADER_PARAMETER(float, LayerContrast)
		SHADER_PARAMETER(FVector3f, Tint)
		SHADER_PARAMETER(uint32, BlendMode)
		SHADER_PARAMETER(float, Opacity)
		SHADER_PARAMETER(uint32, bDistanceFade)
		SHADER_PARAMETER(float, FadeMinDist)
		SHADER_PARAMETER(float, FadeMaxDist)
		SHADER_PARAMETER(float, MotionFade)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};

// Нарисованные тени: картинка умножается на текстуры по зонам яркости (тень / полутень / свет)
class FPaintedShadowsPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FPaintedShadowsPS);
	SHADER_USE_PARAMETER_STRUCT(FPaintedShadowsPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, LightSourceTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)

		SHADER_PARAMETER_TEXTURE(Texture2D, ShadowTexture)
		SHADER_PARAMETER_TEXTURE(Texture2D, MidTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, ZoneSampler)
		SHADER_PARAMETER(uint32, bHasShadowTexture)
		SHADER_PARAMETER(uint32, bHasMidTexture)

		SHADER_PARAMETER(float, LightScale)
		SHADER_PARAMETER(float, LightContrast)
		SHADER_PARAMETER(float, AOStrength)
		SHADER_PARAMETER(float, AOContrast)
		SHADER_PARAMETER(float, ShadowThreshold)
		SHADER_PARAMETER(float, ShadowSoftness)
		SHADER_PARAMETER(float, LightThreshold)
		SHADER_PARAMETER(float, LightSoftness)
		SHADER_PARAMETER(float, EdgeBreakup)
		SHADER_PARAMETER(FVector3f, ShadowColor)
		SHADER_PARAMETER(FVector3f, MidColor)
		SHADER_PARAMETER(float, ShadowTextureStrength)
		SHADER_PARAMETER(float, MidTextureStrength)
		SHADER_PARAMETER(uint32, bOverlayTextures)
		SHADER_PARAMETER(uint32, bWorldSpace)
		SHADER_PARAMETER(float, ScreenScale)
		SHADER_PARAMETER(float, WorldSize)
		SHADER_PARAMETER(float, Intensity)
		SHADER_PARAMETER(uint32, bDebugZones)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};

// Туман войны: последний проход цепочки
class FFogOfWarPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FFogOfWarPS);
	SHADER_USE_PARAMETER_STRUCT(FFogOfWarPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Output)
		SHADER_PARAMETER_STRUCT(FScreenPassTextureViewportParameters, Input)

		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneColorTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, SceneColorSampler)
		SHADER_PARAMETER_TEXTURE(Texture2D, RevealTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, RevealSampler)
		SHADER_PARAMETER(uint32, RevealChannel)
		SHADER_PARAMETER_TEXTURE(Texture2D, EdgeTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, EdgeSampler)
		SHADER_PARAMETER(uint32, bHasEdgeTexture)
		SHADER_PARAMETER(uint32, EdgeChannel)
		SHADER_PARAMETER(float, EdgeTextureSize)

		SHADER_PARAMETER(FVector2f, WorldCenter)
		SHADER_PARAMETER(float, WorldSize)
		SHADER_PARAMETER(float, TransitionScale)
		SHADER_PARAMETER(float, EdgeContrast)
		SHADER_PARAMETER(float, RevealedBrightness)
		SHADER_PARAMETER(FVector3f, FogColor)
		SHADER_PARAMETER(float, FogOpacity)
		SHADER_PARAMETER(float, Intensity)

		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};
