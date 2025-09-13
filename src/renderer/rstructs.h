#ifndef RSTRUCTS_H
#define RSTRUCTS_H

#include "data/profile.h"
#include "data/strings.h"
#include "renderer/vulkan/vconfig.h"
#include <raylib.h>
#define CGLM_FORCE_DEPTH_ZERO_TO_ONE
#include <cglm/cglm.h>

typedef struct {
    alignas(4) uint32_t x;
    alignas(4) uint32_t y;
    alignas(4) uint32_t value;
} Pile;

typedef struct {
    uint32_t value;
    BOOL exists;
} Schrodingnum;

typedef struct {
	RenderTexture2D target;
	size_t index;
    void* reference;
} CPUSwap;

typedef struct {
    Profiler profile;
} RendererStats;

#endif
