#include "OutlineShaders.h"

IMPLEMENT_GLOBAL_SHADER(FOutlineMaskPS,      "/StylizedPostFX/Outline.usf", "OutlineMaskPS",      SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FOutlineCompositePS, "/StylizedPostFX/Outline.usf", "OutlineCompositePS", SF_Pixel);
