#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/BlendableInterface.h"
#include "StylizedPostFXSettings.generated.h"

class UTexture;
class UTexture2D;
class UCurveLinearColor;

UENUM(BlueprintType)
enum class EStylizedOutlineColorSource : uint8
{
	// Цвет материала без света: границы текстур/материалов, тени и блики не дают линий
	BaseColor,
	// Освещённая картинка (до cell shader): ловит ещё и границы теней
	SceneColor,
};

USTRUCT(BlueprintType)
struct FStylizedOutlineSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (ClampMin = "0", UIMin = "1", UIMax = "20"))
	float KernelSizeMin = 1.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (ClampMin = "0", UIMin = "2", UIMax = "20"))
	float KernelSizeMax = 4.0f;

	// По каким данным искать края. Включённые источники складываются (край есть, если сработал любой).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Sources")
	bool bUseNormal = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Sources")
	bool bUseDepth = true;

	// Края по цвету: границы материалов/текстур, которые не видны по геометрии (записки на стене, узор ковра)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Sources")
	bool bUseColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Sources", meta = (EditCondition = "bUseColor"))
	EStylizedOutlineColorSource ColorSource = EStylizedOutlineColorSource::BaseColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (EditCondition = "bUseDepth", UIMin = "0", UIMax = "0.5"))
	float DepthThresholdStart = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (EditCondition = "bUseDepth", UIMin = "0", UIMax = "0.5"))
	float DepthThresholdEnd = 0.1472f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (EditCondition = "bUseNormal", UIMin = "0", UIMax = "0.5"))
	float NormalThresholdStart = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (EditCondition = "bUseNormal", UIMin = "0", UIMax = "0.5"))
	float NormalThresholdEnd = 0.194f;

	// Пороги по цвету: отклик ниже End — линии нет, выше Start — полная линия.
	// Отклик ~0.4 от разницы цветов на границе, поэтому значения маленькие.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (EditCondition = "bUseColor", UIMin = "0", UIMax = "0.5"))
	float ColorThresholdStart = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Laplas", meta = (EditCondition = "bUseColor", UIMin = "0", UIMax = "0.5"))
	float ColorThresholdEnd = 0.03f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MinDist = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MaxDist = 3000.f;

	// Переход от MinDist к MaxDist по log2(дистанции): каждое удвоение — равный шаг. Удобно для улицы.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance")
	bool bLogDistanceBlend = false;

	// Во сколько раз пороги выше на MaxDist (1 — как вблизи, 2 — вдали нужна вдвое большая разница, линий меньше)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance", meta = (ClampMin = "0.1", UIMax = "5"))
	float DepthFarScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance", meta = (ClampMin = "0.1", UIMax = "5"))
	float NormalFarScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Distance", meta = (ClampMin = "0.1", UIMax = "5"))
	float ColorFarScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Mask", meta = (ClampMin = "0", ClampMax = "255"))
	int32 IgnoredStencilValue = 69;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Mask")
	bool bSkipFoliage = true;

	// Цвет линии. С bUseSceneColor умножается на цвет объекта (оттенок), поэтому чёрный = чёрная линия.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline|Color")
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

	// Цвет штрихов. С bUseSceneColor умножается на цвет картинки.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hatching|Color")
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

USTRUCT(BlueprintType)
struct FStylizedCellShaderSettings
{
	GENERATED_BODY()

	// Сколько полос оттенка (по цвету света)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader", meta = (ClampMin = "1", UIMin = "3", UIMax = "48"))
	float ColorCount = 12.f;

	// Резкость перехода между полосами яркости (0 — плавно, 1 — ступенька)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader", meta = (UIMin = "0", UIMax = "1"))
	float SmoothGradient = 1.f;

	// Масштаб ступеньки (0.25 — ровно одна полоса на удвоение света)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader", meta = (UIMin = "0", UIMax = "0.3"))
	float SmoothStepPower = 0.25f;

	// Насколько сильно квантуется яркость (0 — как было, 1 — только полосы)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader", AdvancedDisplay, meta = (UIMin = "0", UIMax = "1"))
	float QuantizeAmount = 0.75f;

	// Ступеньки яркости у металла: шаг = 1/значение (0.365 — полосы в ~2.7 раза шире, металл контрастнее). 1 — как у остальных.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader", AdvancedDisplay, meta = (ClampMin = "0.01", UIMax = "1"))
	float MetallicStepScale = 0.365f;

	// Кривая окраски по яркости (бывший CellCurve, C_CellShader_Chrome). Альфа кривой = сила эффекта.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader|Color")
	TObjectPtr<UCurveLinearColor> CellCurve;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader|Color", meta = (UIMin = "0", UIMax = "1"))
	float ChromaticEffect = 0.f;

	// Ближе MinDist — полный cell shader, дальше MaxDist — исходная картинка
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MinDist = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader|Distance", meta = (ClampMin = "0", Units = "cm"))
	float MaxDist = 3000.f;
};

/**
 * Нарисованные тени (как Custom Shadows из Blacksad): картинка делится на 3 зоны по яркости света,
 * тень и полутень умножаются на свои текстуры (гранж), свет остаётся чистым.
 */
USTRUCT(BlueprintType)
struct FStylizedPaintedShadowSettings
{
	GENERATED_BODY()

	// ---- Маска света ----

	// Множитель света перед порогами (его B). Больше — всё «светлее», теней меньше.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Light", meta = (ClampMin = "0", UIMax = "4"))
	float LightScale = 1.f;

	// Контраст света (его C, степень). Больше — тени гуще и шире.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Light", meta = (ClampMin = "0.1", UIMax = "4"))
	float LightContrast = 1.f;

	// AO затемняет маску в углах и вокруг предметов (0 — выкл)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Light", meta = (ClampMin = "0", ClampMax = "1"))
	float AOStrength = 0.5f;

	// Резкость AO (больше — темнее и шире)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Light", meta = (ClampMin = "0.1", UIMax = "6"))
	float AOContrast = 2.f;

	// ---- Зоны ----

	// Граница «тень -> полутень» (0..1 по маске света)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Zones", meta = (ClampMin = "0", ClampMax = "1"))
	float ShadowThreshold = 0.35f;

	// Ширина перехода на этой границе (0 — ступенька)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Zones", meta = (ClampMin = "0", UIMax = "0.5"))
	float ShadowSoftness = 0.1f;

	// Граница «полутень -> свет»
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Zones", meta = (ClampMin = "0", ClampMax = "1"))
	float LightThreshold = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Zones", meta = (ClampMin = "0", UIMax = "0.5"))
	float LightSoftness = 0.1f;

	// Рваность границ: текстура тени сдвигает пороги, край идёт по пятнам текстуры
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Zones", meta = (ClampMin = "0", UIMax = "1"))
	float EdgeBreakup = 0.3f;

	// Показать зоны: синий — тень, зелёный — полутень, красный — свет
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Zones")
	bool bDebugZones = false;

	// ---- Тень ----

	// Текстура тени (его Noise): гранж, трещины. Пусто — просто цвет.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Shadow")
	TObjectPtr<UTexture2D> ShadowTexture;

	// Цвет тени (умножается). Белый — без затемнения, только текстура. Синеватый/тёплый задаёт настроение.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Shadow")
	FLinearColor ShadowColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Shadow", meta = (ClampMin = "0", ClampMax = "1"))
	float ShadowTextureStrength = 1.f;

	// ---- Полутень ----

	// Текстура полутени (его Param). Пусто — просто цвет.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Mid")
	TObjectPtr<UTexture2D> MidTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Mid")
	FLinearColor MidColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Mid", meta = (ClampMin = "0", ClampMax = "1"))
	float MidTextureStrength = 0.5f;

	// ---- Проекция текстур ----

	// Вкл — серое (0.5) в текстуре = без изменений: тёмные пятна темнят, светлые светлят, общая яркость не падает.
	// Выкл — умножение как в оригинале: белое = без изменений, любая серая текстура темнит всё.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Projection")
	bool bGreyIsNeutral = true;

	// Выкл — текстуры на экране (как у него: при ходьбе тени «текут, как вода»). Вкл — приклеены к миру.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Projection")
	bool bWorldSpace = false;

	// Тайлов на высоту экрана
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Projection", meta = (EditCondition = "!bWorldSpace", ClampMin = "0.01", UIMax = "10"))
	float ScreenScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows|Projection", meta = (EditCondition = "bWorldSpace", ClampMin = "1", Units = "cm"))
	float WorldSize = 200.f;
};

UENUM(BlueprintType)
enum class EStylizedTextureChannel : uint8
{
	Red,
	Green,
	Blue,
	Alpha,
};

/** Туман войны (бывший PPS_FogOfWar). Последний эффект в цепочке. */
USTRUCT(BlueprintType)
struct FStylizedFogOfWarSettings
{
	GENERATED_BODY()

	// Карта раскрытия (RT_PlayerPosition): белое — открыто, чёрное — туман. Пусто — эффект выключен.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War")
	TObjectPtr<UTexture> RevealTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War")
	EStylizedTextureChannel RevealChannel = EStylizedTextureChannel::Red;

	// Центр области, которую покрывает карта (мировые X, Y)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|World")
	FVector2D WorldCenter = FVector2D::ZeroVector;

	// Размер области (квадрат), см
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|World", meta = (ClampMin = "1", Units = "cm"))
	float WorldSize = 5000.f;

	// Текстура края (T_FowOfWar_Mask), натянута на мир: граница тумана идёт по её пятнам. Пусто — ровный край.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Edge")
	TObjectPtr<UTexture2D> EdgeTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Edge")
	EStylizedTextureChannel EdgeChannel = EStylizedTextureChannel::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Edge", meta = (ClampMin = "1", Units = "cm"))
	float EdgeTextureSize = 237.f;

	// Множитель карты перед HeightLerp (в материале 1.2). Больше — открытая зона шире.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Edge", meta = (ClampMin = "0", UIMax = "3"))
	float TransitionScale = 1.2f;

	// Резкость края (0 — как в материале)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Edge", meta = (ClampMin = "0", UIMax = "5"))
	float EdgeContrast = 0.f;

	// Яркость открытой зоны (в материале FOW_Light = 4)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Look", meta = (ClampMin = "0", UIMax = "8"))
	float RevealedBrightness = 4.f;

	// Цвет тумана
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Look")
	FLinearColor FogColor = FLinearColor::Black;

	// Насколько туман закрывает картинку (0 — как в материале: скрытое просто без подсветки)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War|Look", meta = (ClampMin = "0", ClampMax = "1"))
	float FogOpacity = 1.f;
};

UENUM(BlueprintType)
enum class EStylizedOverlayChannel : uint8
{
	RGB,
	Red,
	Green,
	Blue,
	Alpha,
};

UENUM(BlueprintType)
enum class EStylizedOverlayBlend : uint8
{
	// 0.5 — без изменений, тёмное темнит, светлое светлит (зерно, разводы)
	Overlay,
	// 1 — без изменений, всё темнее (грязь, пятна)
	Multiply,
	// 0 — без изменений, всё светлее (выцветание, блики бумаги)
	Screen,
	// Только яркость, оттенок не меняется; 0.5 — без изменений
	Value,
};

USTRUCT(BlueprintType)
struct FStylizedOverlayLayer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	bool bEnabled = true;

	// Текстура слоя (гранж, холст, акварельные пятна). Пусто — слой пропускается.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	TObjectPtr<UTexture2D> Texture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	EStylizedOverlayChannel Channel = EStylizedOverlayChannel::Red;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	EStylizedOverlayBlend BlendMode = EStylizedOverlayBlend::Overlay;

	// Сила слоя. Делайте несколько слабых слоёв, а не один сильный — иначе видно «картинку поверх экрана».
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (ClampMin = "0", ClampMax = "1"))
	float Opacity = 0.3f;

	// Цвет слоя (тёплые/синие пятна). Умножается на текстуру.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	FLinearColor Tint = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (ClampMin = "0.01", UIMax = "4"))
	float Power = 1.f;

	// Контраст вокруг 0.5
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (ClampMin = "0", UIMax = "4"))
	float Contrast = 1.f;

	// Вкл — текстура на объектах мира (пятна на стенах). Выкл — поверх экрана (зерно, холст).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Projection")
	bool bWorldSpace = false;

	// Тайлов на высоту экрана
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Projection", meta = (EditCondition = "!bWorldSpace", ClampMin = "0.01", UIMax = "20"))
	float ScreenScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Projection", meta = (EditCondition = "bWorldSpace", ClampMin = "1", Units = "cm"))
	float WorldSize = 200.f;

	// Резкость перехода проекций на углах объектов
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Projection", meta = (EditCondition = "bWorldSpace", ClampMin = "1", UIMax = "16"))
	float WorldContrast = 4.f;

	// Слой исчезает с дистанцией: полный до MinDist, ноль на MaxDist
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Fade")
	bool bDistanceFade = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Fade", meta = (EditCondition = "bDistanceFade", ClampMin = "0", Units = "cm"))
	float MinDist = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Fade", meta = (EditCondition = "bDistanceFade", ClampMin = "0", Units = "cm"))
	float MaxDist = 3000.f;

	// Насколько слой гаснет в движении (маска движения: экранный слой — всё, что едет; мировой — движущиеся объекты)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer|Fade", meta = (ClampMin = "0", ClampMax = "1"))
	float MotionFade = 0.f;
};

USTRUCT(BlueprintType)
struct FStylizedKuwaharaSettings
{
	GENERATED_BODY()

	// Размер окна в пикселях. Цена растёт как (X+1)*(Y+1)*4 выборок на пиксель.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kuwahara", meta = (ClampMin = "1", ClampMax = "10"))
	int32 RadiusX = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kuwahara", meta = (ClampMin = "1", ClampMax = "10"))
	int32 RadiusY = 5;

	// Поворачивать окно вдоль краёв (мазки идут по форме). Выкл — классический Kuwahara.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kuwahara")
	bool bOrientToEdges = true;
};

/** Пресет cell shader. */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedCellShaderPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CellShader", meta = (ShowOnlyInnerProperties))
	FStylizedCellShaderSettings Settings;
};

/** Пресет нарисованных теней. */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedPaintedShadowsPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Painted Shadows", meta = (ShowOnlyInnerProperties))
	FStylizedPaintedShadowSettings Settings;
};

/** Пресет тумана войны. */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedFogOfWarPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Of War", meta = (ShowOnlyInnerProperties))
	FStylizedFogOfWarSettings Settings;
};

/** Пресет слоёв наложения: текстуры поверх картинки (зерно, холст, акварельные пятна). Не больше 8 слоёв. */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedOverlayPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	// Применяются сверху вниз
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay", meta = (TitleProperty = "Texture"))
	TArray<FStylizedOverlayLayer> Layers;
};

/** Пресет Kuwahara. */
UCLASS(BlueprintType)
class STYLIZEDPOSTFXSETTINGS_API UStylizedKuwaharaPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kuwahara", meta = (ShowOnlyInnerProperties))
	FStylizedKuwaharaSettings Settings;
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
	// Порядок эффектов: Cell Shader -> Kuwahara -> Painted Shadows -> Overlay -> Hatching -> Outline -> Fog Of War

	// Пресет cell shader. Пусто — выключен.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedCellShaderPreset> CellShader;

	// Пресет Kuwahara. Пусто — выключен.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedKuwaharaPreset> Kuwahara;

	// Нарисованные тени (гранж в тенях). Пусто — выключены.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedPaintedShadowsPreset> PaintedShadows;

	// Слои наложения (зерно, холст, пятна). Пусто — выключены.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedOverlayPreset> Overlay;

	// Пресет контура. Пусто — контура нет.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedOutlinePreset> Outline;

	// Пресет штриховки. Пусто — штриховки нет.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedHatchingPreset> Hatching;

	// Туман войны (последний: затемняет и штриховку, и контур). Пусто — выключен.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UStylizedFogOfWarPreset> FogOfWar;

	// Общая маска движения (её используют эффекты выше)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ShowOnlyInnerProperties))
	FStylizedMotionSettings Motion;

	virtual void OverrideBlendableSettings(FSceneView& View, float Weight) const override;
};
