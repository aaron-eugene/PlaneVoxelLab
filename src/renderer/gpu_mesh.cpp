///////////////////////////////////////////////////////////////////////////////
// renderer/gpu_mesh.cpp
// =====================
//
// Implements OpenGL GPU mesh creation and destruction.
//
///////////////////////////////////////////////////////////////////////////////

#include "renderer/gpu_mesh.h"

#include "renderer/render_vertex.h"

#include <glad/glad.h>

#include <glm/ext/vector_float4.hpp>

#include <cassert>
#include <cstddef>
#include <cstdint>

/***********************************************************
* GPU Mesh Creation Constants
************************************************************/

static constexpr uint32_t POSITION_ATTRIBUTE_LOCATION = 0;
static constexpr uint32_t NORMAL_ATTRIBUTE_LOCATION = 1;
static constexpr uint32_t COLOR_ATTRIBUTE_LOCATION = 2;
static constexpr uint32_t TILE_UV_ATTRIBUTE_LOCATION = 3;
static constexpr uint32_t SMOOTH_NORMAL_ATTRIBUTE_LOCATION = 4;
static constexpr uint32_t MATERIAL_WEIGHT_ATTRIBUTE_LOCATION = 5;

static constexpr uint32_t COLORED_VERTEX_COLOR_ATTRIBUTE_LOCATION = 1;

static constexpr uint32_t VERTEX_BUFFER_BINDING_INDEX = 0;
static constexpr uint32_t SMOOTH_NORMAL_BUFFER_BINDING_INDEX = 1;
static constexpr uint32_t MATERIAL_WEIGHT_BUFFER_BINDING_INDEX = 2;

/***********************************************************
* GPU Mesh Creation Helpers
************************************************************/

static void assertEmptyGpuMesh(
	[[maybe_unused]] const GpuMesh& mesh)
{
	assert(mesh.vertexArray == 0);
	assert(mesh.vertexBuffer == 0);
	assert(mesh.indexBuffer == 0);
	assert(mesh.vertexCount == 0);
	assert(mesh.indexCount == 0);
}

static void assertValidGpuMeshSource(
	[[maybe_unused]] const void* vertices,
	[[maybe_unused]] uint32_t vertexCount,
	[[maybe_unused]] const uint32_t* indices,
	[[maybe_unused]] uint32_t indexCount,
	[[maybe_unused]] uint32_t vertexStride)
{
	assert(vertices != nullptr);
	assert(vertexCount > 0);
	assert(indices != nullptr);
	assert(indexCount > 0);
	assert(vertexStride > 0);
}

static bool createGpuMeshStorage(
	GpuMesh& mesh,
	const void* vertices,
	uint32_t vertexCount,
	uint32_t vertexStride,
	const uint32_t* indices,
	uint32_t indexCount,
	GpuPrimitiveType primitiveType)
{
	assertEmptyGpuMesh(mesh);

	assertValidGpuMeshSource(
		vertices,
		vertexCount,
		indices,
		indexCount,
		vertexStride);

	glCreateVertexArrays(
		1,
		&mesh.vertexArray);

	if (mesh.vertexArray == 0)
	{
		destroyGpuMesh(mesh);
		return false;
	}

	glCreateBuffers(
		1,
		&mesh.vertexBuffer);

	if (mesh.vertexBuffer == 0)
	{
		destroyGpuMesh(mesh);
		return false;
	}

	glCreateBuffers(
		1,
		&mesh.indexBuffer);

	if (mesh.indexBuffer == 0)
	{
		destroyGpuMesh(mesh);
		return false;
	}

	mesh.vertexCount = vertexCount;
	mesh.indexCount = indexCount;
	mesh.primitiveType = primitiveType;

	const size_t vertexDataSize =
		static_cast<size_t>(vertexStride) *
		static_cast<size_t>(vertexCount);

	const size_t indexDataSize =
		sizeof(uint32_t) *
		static_cast<size_t>(indexCount);

	glNamedBufferData(
		mesh.vertexBuffer,
		static_cast<GLsizeiptr>(vertexDataSize),
		vertices,
		GL_STATIC_DRAW);

	glNamedBufferData(
		mesh.indexBuffer,
		static_cast<GLsizeiptr>(indexDataSize),
		indices,
		GL_STATIC_DRAW);

	glVertexArrayVertexBuffer(
		mesh.vertexArray,
		VERTEX_BUFFER_BINDING_INDEX,
		mesh.vertexBuffer,
		0,
		static_cast<GLsizei>(vertexStride));

	glVertexArrayElementBuffer(
		mesh.vertexArray,
		mesh.indexBuffer);

	return true;
}

static void configureFloatVertexAttribute(
	const GpuMesh& mesh,
	uint32_t attributeLocation,
	int componentCount,
	uint32_t byteOffset)
{
	assert(mesh.vertexArray != 0);
	assert(componentCount > 0);

	glEnableVertexArrayAttrib(
		mesh.vertexArray,
		attributeLocation);

	glVertexArrayAttribFormat(
		mesh.vertexArray,
		attributeLocation,
		componentCount,
		GL_FLOAT,
		GL_FALSE,
		byteOffset);

	glVertexArrayAttribBinding(
		mesh.vertexArray,
		attributeLocation,
		VERTEX_BUFFER_BINDING_INDEX);
}

static void configureColoredVertexLayout(
	const GpuMesh& mesh)
{
	configureFloatVertexAttribute(
		mesh,
		POSITION_ATTRIBUTE_LOCATION,
		3,
		static_cast<uint32_t>(
			offsetof(
				ColoredVertex,
				position)));

	configureFloatVertexAttribute(
		mesh,
		COLORED_VERTEX_COLOR_ATTRIBUTE_LOCATION,
		3,
		static_cast<uint32_t>(
			offsetof(
				ColoredVertex,
				color)));
}

static void configureStandardVertexLayout(
	const GpuMesh& mesh)
{
	configureFloatVertexAttribute(
		mesh,
		POSITION_ATTRIBUTE_LOCATION,
		3,
		static_cast<uint32_t>(
			offsetof(
				StandardVertex,
				position)));

	configureFloatVertexAttribute(
		mesh,
		NORMAL_ATTRIBUTE_LOCATION,
		3,
		static_cast<uint32_t>(
			offsetof(
				StandardVertex,
				normal)));

	configureFloatVertexAttribute(
		mesh,
		COLOR_ATTRIBUTE_LOCATION,
		3,
		static_cast<uint32_t>(
			offsetof(
				StandardVertex,
				color)));

	configureFloatVertexAttribute(
		mesh,
		TILE_UV_ATTRIBUTE_LOCATION,
		2,
		static_cast<uint32_t>(
			offsetof(
				StandardVertex,
				tileUv)));
}

/***********************************************************
* GPU Mesh Interface
************************************************************/

void attachGpuMeshSmoothNormals(
	const GpuMesh& mesh,
	uint32_t normalBuffer)
{
	assert(mesh.vertexArray != 0);
	assert(normalBuffer != 0);

	glVertexArrayVertexBuffer(
		mesh.vertexArray,
		SMOOTH_NORMAL_BUFFER_BINDING_INDEX,
		normalBuffer,
		0,
		static_cast<GLsizei>(sizeof(glm::vec4)));

	glEnableVertexArrayAttrib(
		mesh.vertexArray,
		SMOOTH_NORMAL_ATTRIBUTE_LOCATION);

	glVertexArrayAttribFormat(
		mesh.vertexArray,
		SMOOTH_NORMAL_ATTRIBUTE_LOCATION,
		3,
		GL_FLOAT,
		GL_FALSE,
		0);

	glVertexArrayAttribBinding(
		mesh.vertexArray,
		SMOOTH_NORMAL_ATTRIBUTE_LOCATION,
		SMOOTH_NORMAL_BUFFER_BINDING_INDEX);
}

void attachGpuMeshMaterialWeights(
	const GpuMesh& mesh,
	uint32_t weightBuffer)
{
	assert(mesh.vertexArray != 0);
	assert(weightBuffer != 0);

	glVertexArrayVertexBuffer(
		mesh.vertexArray,
		MATERIAL_WEIGHT_BUFFER_BINDING_INDEX,
		weightBuffer,
		0,
		static_cast<GLsizei>(sizeof(glm::vec4)));

	glEnableVertexArrayAttrib(
		mesh.vertexArray,
		MATERIAL_WEIGHT_ATTRIBUTE_LOCATION);

	glVertexArrayAttribFormat(
		mesh.vertexArray,
		MATERIAL_WEIGHT_ATTRIBUTE_LOCATION,
		4,
		GL_FLOAT,
		GL_FALSE,
		0);

	glVertexArrayAttribBinding(
		mesh.vertexArray,
		MATERIAL_WEIGHT_ATTRIBUTE_LOCATION,
		MATERIAL_WEIGHT_BUFFER_BINDING_INDEX);
}

bool createColoredGpuMesh(
	GpuMesh& mesh,
	const ColoredVertex* vertices,
	uint32_t vertexCount,
	const uint32_t* indices,
	uint32_t indexCount,
	GpuPrimitiveType primitiveType)
{
	if (!createGpuMeshStorage(
		mesh,
		vertices,
		vertexCount,
		static_cast<uint32_t>(
			sizeof(ColoredVertex)),
		indices,
		indexCount,
		primitiveType))
	{
		return false;
	}

	configureColoredVertexLayout(mesh);

	return true;
}

bool createStandardGpuMesh(
	GpuMesh& mesh,
	const StandardVertex* vertices,
	uint32_t vertexCount,
	const uint32_t* indices,
	uint32_t indexCount,
	GpuPrimitiveType primitiveType)
{
	if (!createGpuMeshStorage(
		mesh,
		vertices,
		vertexCount,
		static_cast<uint32_t>(
			sizeof(StandardVertex)),
		indices,
		indexCount,
		primitiveType))
	{
		return false;
	}

	configureStandardVertexLayout(mesh);

	return true;
}

void destroyGpuMesh(
	GpuMesh& mesh)
{
	if (mesh.indexBuffer != 0)
	{
		glDeleteBuffers(
			1,
			&mesh.indexBuffer);
	}

	if (mesh.vertexBuffer != 0)
	{
		glDeleteBuffers(
			1,
			&mesh.vertexBuffer);
	}

	if (mesh.vertexArray != 0)
	{
		glDeleteVertexArrays(
			1,
			&mesh.vertexArray);
	}

	mesh = {};
}
