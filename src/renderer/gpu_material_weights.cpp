
///////////////////////////////////////////////////////////////////////////////
// renderer/gpu_material_weights.cpp
// ===================================
//
// Implements GPU buffer management and uploads for per-vertex
// terrain material weights.
//
///////////////////////////////////////////////////////////////////////////////

#include "renderer/gpu_material_weights.h"

#include <glad/glad.h>

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>

/***********************************************************
* GPU Material Weight Buffer Lifecycle
************************************************************/

bool createGpuMaterialWeightBuffer(
	GpuMaterialWeightBuffer& buffer,
	uint32_t weightCount)
{
	assert(buffer.handle == 0);
	assert(buffer.weightCount == 0);
	assert(weightCount > 0);

	const uint64_t bufferSize =
		static_cast<uint64_t>(weightCount) *
		sizeof(glm::vec4);

	if (bufferSize >
		static_cast<uint64_t>(
			std::numeric_limits<GLsizeiptr>::max()))
	{
		std::printf(
			"Material-weight buffer size exceeds GLsizeiptr.\n");

		return false;
	}

	glCreateBuffers(
		1,
		&buffer.handle);

	if (buffer.handle == 0)
	{
		std::printf(
			"Failed to create material-weight buffer.\n");

		return false;
	}

	glNamedBufferData(
		buffer.handle,
		static_cast<GLsizeiptr>(bufferSize),
		nullptr,
		GL_DYNAMIC_DRAW);

	buffer.weightCount = weightCount;

	return true;
}

void destroyGpuMaterialWeightBuffer(
	GpuMaterialWeightBuffer& buffer)
{
	if (buffer.handle != 0)
	{
		glDeleteBuffers(
			1,
			&buffer.handle);
	}

	buffer = {};
}

/***********************************************************
* GPU Material Weight Upload
************************************************************/

void updateGpuMaterialWeightBuffer(
	const GpuMaterialWeightBuffer& buffer,
	const glm::vec4* weights,
	uint32_t weightCount)
{
	assert(buffer.handle != 0);
	assert(weights != nullptr);
	assert(weightCount == buffer.weightCount);

	const GLsizeiptr dataSize =
		static_cast<GLsizeiptr>(
			static_cast<uint64_t>(weightCount) *
			sizeof(glm::vec4));

	glNamedBufferSubData(
		buffer.handle,
		0,
		dataSize,
		weights);
}
