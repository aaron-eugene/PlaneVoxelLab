
///////////////////////////////////////////////////////////////////////////////
// renderer/gpu_material_weights.h
// =================================
//
// Declares GPU storage for per-vertex terrain material weights.
//
// Material weights are calculated separately on the CPU and
// uploaded for interpolation during surface rendering.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include <cstdint>

#include <glm/ext/vector_float4.hpp>

/***********************************************************
* GPU Material Weight Types
************************************************************/

struct GpuMaterialWeightBuffer
{
	uint32_t handle = 0;
	uint32_t weightCount = 0;
};

/***********************************************************
* GPU Material Weight Buffer Lifecycle
************************************************************/

bool createGpuMaterialWeightBuffer(
	GpuMaterialWeightBuffer& buffer,
	uint32_t weightCount);

void destroyGpuMaterialWeightBuffer(
	GpuMaterialWeightBuffer& buffer);

/***********************************************************
* GPU Material Weight Upload
************************************************************/

void updateGpuMaterialWeightBuffer(
	const GpuMaterialWeightBuffer& buffer,
	const glm::vec4* weights,
	uint32_t weightCount);
