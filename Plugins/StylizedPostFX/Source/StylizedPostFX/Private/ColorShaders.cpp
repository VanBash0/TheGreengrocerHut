#include "ColorShaders.h"

IMPLEMENT_GLOBAL_SHADER(FCellShaderPS, "/StylizedPostFX/CellShader.usf", "CellShaderPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FKuwaharaPS,   "/StylizedPostFX/Kuwahara.usf",   "KuwaharaPS",   SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FPaintedShadowsPS, "/StylizedPostFX/PaintedShadows.usf", "PaintedShadowsPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FFogOfWarPS, "/StylizedPostFX/FogOfWar.usf", "FogOfWarPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FOverlayPS,    "/StylizedPostFX/Overlay.usf",    "OverlayPS",    SF_Pixel);
