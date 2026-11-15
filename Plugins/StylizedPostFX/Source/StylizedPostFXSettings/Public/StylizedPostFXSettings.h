#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/BlendableInterface.h"
#include "StylizedPostFXSettings.generated.h"

class UTexture2D;

USTRUCT(BlueprintType)
struct FStylizedOutlineSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (ClampMin = "0", UIMin = "1", UIMax = "20"))
	float KernelSizeMin = 1.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (ClampMin = "0", UIMin = "2", UIMax = "20"))
	float KernelSizeMax = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (UIMin = "0", UIMax = "0.5"))
	float DepthThresholdStart = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (UIMin = "0", UIMax = "0.5"))
	float DepthThresholdEnd = 0.1472f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (UIMin = "0", UIMax = "0.5"))
	float NormalThresholdStart = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (UIMin = "0", UIMax = "0.5"))
	float NormalThresholdEnd = 0.194f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MinDist = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MaxDist = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Mask", meta = (ClampMin = "0", ClampMax = "255"))
	int32 IgnoredStencilValue = 69;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Mask")
	bool bSkipFoliage = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Color", meta = (EditCondition = "!bUseSceneColor"))
	FLinearColor Color = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Color", meta = (ClampMin = "0"))
	float Brightness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Color")
	bool bUseSceneColor = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Color", meta = (EditCondition = "bUseSceneColor", ClampMin = "1", ClampMax = "8"))
	int32 SceneColorSearchRadius = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Color", meta = (EditCondition = "bUseSceneColor", ClampMin = "0", UIMax = "0.3"))
	float SceneColorDepthTolerance = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Noise")
	bool bNoiseEnabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Noise")
	TObjectPtr<UTexture2D> NoiseTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Noise", meta = (ClampMin = "1", Units = "cm"))
	float NoiseTextureSize = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Noise")
	float NoiseStrength = 0.001f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Noise", meta = (ClampMin = "0", Units = "cm"))
	float NoiseMinDist = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Noise", meta = (ClampMin = "0", Units = "cm"))
	float NoiseMaxDist = 1000.f;
};

USTRUCT(BlueprintType)
struct FStylizedHatchingLayer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Mask", meta = (UIMin = "0", UIMax = "1.0"))
	float MinLightness = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Mask", meta = (UIMin = "0", UIMax = "1.0"))
	float MaxLightness = 0.1f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (UIMin = "0"))
	int32 LineCount = 200;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (UIMin = "0", UIMax = "1.0"))
	float LineAngle = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (UIMin = "0"))
	float LineThickness = 0.1f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (ClampMin = "0.001", UIMax = "1.0"))
	float LineSoftness = 0.3f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (UIMin = "0", UIMax = "1.0"))
	float LineOpacity = 0.8f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Voronoi", meta = (UIMin = "0"))
	float VoronoiDensity = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Voronoi")
	float VoronoiRandomSeed = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Voronoi", meta = (UIMin = "0", UIMax = "1.0"))
	float VoronoiMaxLineRotation = 0.0f;

	// Насколько ячейки Voronoi вытянуты вдоль штриха (1 = круглые). Площадь ячейки сохраняется.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Voronoi", meta = (ClampMin = "0.01", UIMin = "1", UIMax = "5"))
	float VoronoiSkew = 2.0f;

	// Случайное изменение густоты линий в каждой ячейке (0 = нет, 0.2 = ±10%)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Voronoi", meta = (ClampMin = "0", UIMax = "1"))
	float LineDensityVariation = 0.1f;

	// Учитывать AO (в видео — только для светлых слоёв)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Mask")
	bool bUseAO = true;
};

USTRUCT(BlueprintType)
struct FStylizedHatchingSettings
{
	GENERATED_BODY()

	// Значения по умолчанию — из видео Visual Tech Art «Cross-Hatching material Post Process» (11:00).
	// Слои от светлого к тёмному; пары перпендикулярны, два тёмных повёрнуты на 45°.
	FStylizedHatchingSettings()
	{
		SetupLayer(Layers[0], 0.5f,   0.8f,   300, 0.25f,  0.2f, 20.f, 0.f, 2.5f, 0.01f, true);
		SetupLayer(Layers[1], 0.2f,   0.5f,   350, 0.0f,   0.3f, 20.f, 1.f, 2.5f, 0.01f, true);
		SetupLayer(Layers[2], 0.075f, 0.2f,   400, 0.125f, 0.5f, 23.f, 2.f, 2.0f, 0.02f, false);
		SetupLayer(Layers[3], 0.0f,   0.075f, 450, 0.375f, 0.8f, 25.f, 3.f, 2.0f, 0.03f, false);
	}

	UPROPERTY(EditAnywhere, Category = "Hatching|Layers")
	FStylizedHatchingLayer Layers[4];

	// Маска слоя ступенькой (floor, как было в твоём материале) вместо плавной (как в видео)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Layers")
	bool bHardMask = false;

	// Штрихи в мире (трипланар по 3 плоскостям, как MF_HatchingLine_World) вместо экрана.
	// Статичная геометрия не плывёт совсем; движущиеся объекты «проезжают» сквозь узор.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines")
	bool bWorldAligned = false;

	// Мировой режим: сколько см мира приходится на «1 экран» узора. Line Count = линий на этот отрезок.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (EditCondition = "bWorldAligned", ClampMin = "1", Units = "cm"))
	float WorldScale = 1000.f;

	// Мировой режим: резкость перехода между плоскостями трипланара (больше — жёстче шов)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (EditCondition = "bWorldAligned", ClampMin = "0", UIMax = "100"))
	float WorldProjectionContrast = 50.f;

	// Экранный режим: штрихи «прилипают» к миру при ПОВОРОТЕ камеры (точно — в центре экрана).
	// При перемещении камеры всё ещё немного скользят.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (EditCondition = "!bWorldAligned"))
	bool bLockToCameraRotation = true;

	// Освещённость, ниже которой всё просто заливается цветом штриха (сплошной чёрный). 0 = выключено.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Total Black", meta = (ClampMin = "0", UIMax = "0.3"))
	float TotalBlack = 0.f;

	// Мягкость края заливки
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Total Black", meta = (ClampMin = "0.0001", UIMax = "0.1"))
	float TotalBlackSoftness = 0.01f;

	// При движении штрихи не пропадают, а сливаются в пятно (толщина растёт до 1) — тон сохраняется.
	// Экран: любое движение на экране (камера + объекты). World Aligned: только движущиеся объекты.
	// Нужна включённая секция Motion. 0 = не реагировать, 1 = в движении сплошное пятно.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Motion", meta = (ClampMin = "0", ClampMax = "1"))
	float MotionThicken = 1.f;

	// Густота линий подстраивается под разрешение: при любом разрешении штрих одной толщины в пикселях
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines")
	bool bScaleWithResolution = true;

	// Высота экрана, для которой подобран Line Count
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Lines", meta = (EditCondition = "bScaleWithResolution", ClampMin = "1"))
	float ReferenceHeight = 1080.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MinDist = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MaxDist = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|AO", meta = (ClampMin = "0"))
	float MinAO = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|AO", meta = (ClampMin = "0"))
	float MaxAO = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Paper")
	TObjectPtr<UTexture2D> PaperTexture;

	// false — бумага лежит на экране, как лист (как в видео). true — проецируется на мир (трипланар).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Paper")
	bool bPaperWorldSpace = false;

	// Сколько раз текстура бумаги повторяется по высоте экрана (экранный режим)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Paper", meta = (EditCondition = "!bPaperWorldSpace", ClampMin = "0.01"))
	float PaperScreenScale = 2.0f;

	// Размер тайла бумаги в мире (мировой режим)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Paper", meta = (EditCondition = "bPaperWorldSpace", ClampMin = "0.01", Units = "cm"))
	float PaperTextureSize = 10.0f;

	// Контраст бумаги (CheapContrast)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Paper", meta = (ClampMin = "0"))
	float PaperIntensity = 2.0f;

	// Насколько бумага меняет толщину линий (в видео — «слегка»)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Paper", meta = (ClampMin = "0", UIMax = "1"))
	float PaperThicknessAmount = 0.15f;

	// Бумага еле заметным фоном поверх всей картинки (как в видео). 0 = бумага только для неровности линий.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Paper", meta = (ClampMin = "0", UIMax = "1"))
	float PaperBackgroundOpacity = 0.0f;

	// Дополнительная глубина теней: затемнение теневой стороны по N·L (видео 11:42)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Shadow Depth", meta = (ClampMin = "0", UIMax = "1"))
	float ShadowDepthOpacity = 0.3f;

	// Кривая затемнения (больше — затемнение только в глубине тени)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Shadow Depth", meta = (ClampMin = "0.01", UIMax = "4"))
	float ShadowDepthPower = 1.5f;

	// Сколько бумага «шумит» в границе тени
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Shadow Depth", meta = (ClampMin = "0", UIMax = "1"))
	float ShadowDepthPaperNoise = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Color", meta = (EditCondition = "!bUseSceneColor"))
	FLinearColor Color = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Color", meta = (ClampMin = "0.0"))
	float Brightness = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Color")
	bool bUseSceneColor = false;

private:
	static void SetupLayer(FStylizedHatchingLayer& L, float MinLight, float MaxLight, int32 Count, float Angle,
		float Thickness, float VorDensity, float VorSeed, float VorSkew, float VorMaxRot, bool bAO)
	{
		L.MinLightness           = MinLight;
		L.MaxLightness           = MaxLight;
		L.LineCount              = Count;
		L.LineAngle              = Angle;
		L.LineThickness          = Thickness;
		L.LineSoftness           = 0.3f;
		L.LineOpacity            = 0.8f;
		L.VoronoiDensity         = VorDensity;
		L.VoronoiRandomSeed      = VorSeed;
		L.VoronoiSkew            = VorSkew;
		L.VoronoiMaxLineRotation = VorMaxRot;
		L.bUseAO                 = bAO;
	}
};

/**
 * Общая маска движения (один буфер на кадр, им пользуются разные эффекты).
 * Канал R — движение на экране (камера + объекты), G — только движение объектов.
 * Плавная: нарастает и затухает во времени (своя история для каждой камеры).
 */
USTRUCT(BlueprintType)
struct FStylizedMotionSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	bool bEnabled = true;

	// Скорость (в высотах экрана за секунду), с которой маска начинает расти
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0", UIMax = "1"))
	float MinSpeed = 0.05f;

	// Скорость, при которой маска = 1
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.001", UIMax = "2"))
	float MaxSpeed = 0.5f;

	// Как быстро маска включается (больше — быстрее)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.01", UIMax = "30"))
	float RiseSpeed = 12.f;

	// Как быстро маска гаснет после остановки (меньше — дольше «хвост»)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.01", UIMax = "30"))
	float FallSpeed = 3.f;
};

/** Пресет контура. Создаётся отдельным Data Asset и подключается в итоговый UStylizedPostFXSettings. */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedOutlinePreset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline", meta = (ShowOnlyInnerProperties))
	FStylizedOutlineSettings Settings;
};

/** Пресет штриховки. Создаётся отдельным Data Asset и подключается в итоговый UStylizedPostFXSettings. */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedHatchingPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching", meta = (ShowOnlyInnerProperties))
	FStylizedHatchingSettings Settings;
};

/**
 * Итоговый шейдер: кладётся в Post Process Volume / SceneCapture.
 * Эффект включён, если в нём выбран пресет; пустое поле = эффект выключен.
 */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedPostFXSettings : public UDataAsset, public IBlendableInterface
{
	GENERATED_BODY()

public:
	// Пресет контура. Пусто — контура нет.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedOutlinePreset> Outline;

	// Пресет штриховки. Пусто — штриховки нет.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedHatchingPreset> Hatching;

	// Общая маска движения (её используют эффекты выше)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ShowOnlyInnerProperties))
	FStylizedMotionSettings Motion;

	virtual void OverrideBlendableSettings(FSceneView& View, float Weight) const override;
};
