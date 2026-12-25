#pragma once

#include "SceneViewExtension.h"
#include "RenderGraphFwd.h"
#include "RendererInterface.h"

struct FStylizedPostFXBlendData;

class FStylizedViewExtension : public FSceneViewExtensionBase
{
public:
	FStylizedViewExtension(const FAutoRegister& AutoRegister);

	virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& View, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled) override;

private:
	// Вся цепочка: Cell Shader -> Kuwahara -> Painted Shadows -> Overlay -> Hatching -> Outline -> Fog Of War
	FScreenPassTexture PostFX_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs);

	FScreenPassTexture AddCellShaderPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data);
	FScreenPassTexture AddKuwaharaPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data);

	// LightSource — откуда брать свет (картинка после cell shader, до Kuwahara)
	FScreenPassTexture AddPaintedShadowsPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FScreenPassTexture& LightSource, const FStylizedPostFXBlendData& Data);

	// Контур: маска краёв (по Original — нетронутой картинке) + наложение
	FScreenPassTexture AddOutlinePasses(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FScreenPassTexture& Original, const FStylizedPostFXBlendData& Data);

	FScreenPassTexture AddFogOfWarPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data);

	// Все слои наложения по очереди (один проход на слой)
	FScreenPassTexture AddOverlayPasses(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, FScreenPassTexture SceneColor, const FStylizedPostFXBlendData& Data, FRDGTextureRef MotionMask);

	// LightSource — откуда штриховка берёт освещённость (картинка после cell shader)
	FScreenPassTexture AddHatchingPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FScreenPassTexture& LightSource, const FStylizedPostFXBlendData& Data, FRDGTextureRef MotionMask);

	// Общая маска движения кадра (RG: экран / объекты). nullptr, если Motion выключен.
	FRDGTextureRef AddMotionMaskPass(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs, const FScreenPassTexture& SceneColor, const FStylizedPostFXBlendData& Data);

	// История маски движения для каждого view. TUniquePtr — чтобы адрес не менялся при росте TMap
	// (RDG пишет в него результат уже после того, как мы вернулись из функции).
	struct FMotionHistory
	{
		TRefCountPtr<IPooledRenderTarget> Texture;
	};
	TMap<uint32, TUniquePtr<FMotionHistory>> MotionHistories;

	static const FStylizedPostFXBlendData* FindBlendData(const FSceneView& View);

	// Сдвиг узора штриховки, накопленный из поворотов камеры (свой для каждого view).
	// Трогаем ТОЛЬКО на render thread — там кадры идут по очереди, блокировки не нужны.
	struct FHatchCameraState
	{
		FVector2D Offset   = FVector2D::ZeroVector;
		float     PrevYaw   = 0.f;
		float     PrevPitch = 0.f;
		bool      bValid    = false;
	};
	TMap<uint32, FHatchCameraState> HatchCameraStates;

	FVector2f UpdateHatchCameraOffset(const FSceneView& View);
};
