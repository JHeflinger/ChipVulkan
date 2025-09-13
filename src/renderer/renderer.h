#ifndef RENDERER_H
#define RENDERER_H

#include "renderer/rstructs.h"

void OverrideResolution(size_t x, size_t y);

void InitializeRenderer();

void DestroyRenderer();

void Render();

void Draw(float x, float y, float w, float h);

float RenderTime();

Vector2 RenderResolution();

float RenderFrameTime();

#endif
