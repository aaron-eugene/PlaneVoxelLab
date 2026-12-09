
///////////////////////////////////////////////////////////////////////////////
// lab_debug/voxel_highlight.cpp
// =============================
//
// Implements reusable voxel wireframe geometry and rendering.
//
///////////////////////////////////////////////////////////////////////////////

#include "lab_debug/voxel_highlight.h"

#include "renderer/render_vertex.h"
#include "renderer/renderer.h"
#include "spatial/spatial_constants.h"

#include <glm/ext/matrix_transform.hpp>
#include <glm/vec3.hpp>

#include <cassert>
#include <cstdint>
#include <vector>

/***********************************************************
* Constants
************************************************************/

static constexpr uint32_t VOXEL_HIGHLIGHT_CORNER_COUNT = 8;
static constexpr uint32_t VOXEL_HIGHLIGHT_EDGE_COUNT = 12;

/***********************************************************
* File-Local Helpers
************************************************************/

static void buildVoxelHighlightCpuMesh(
	std::vector<ColoredVertex>& vertices,
	std::vector<uint32_t>& indices)
{
	vertices.clear();
	indices.clear();

	vertices.reserve(VOXEL_HIGHLIGHT_CORNER_COUNT);
	indices.reserve(VOXEL_HIGHLIGHT_EDGE_COUNT * 2);

	const glm::vec3 color(1.0f);

	const float minCoord = 0.0f;
	const float maxCoord = 1.0f;

	const glm::vec3 corners[VOXEL_HIGHLIGHT_CORNER_COUNT] =
	{
		{ minCoord, minCoord, minCoord },
		{ maxCoord, minCoord, minCoord },
		{ maxCoord, maxCoord, minCoord },
		{ minCoord, maxCoord, minCoord },

		{ minCoord, minCoord, maxCoord },
		{ maxCoord, minCoord, maxCoord },
		{ maxCoord, maxCoord, maxCoord },
		{ minCoord, maxCoord, maxCoord }
	};

	for (uint32_t cornerIndex = 0;
		cornerIndex < VOXEL_HIGHLIGHT_CORNER_COUNT;
		++cornerIndex)
	{
		vertices.push_back(
			{ corners[cornerIndex], color });
	}

	const uint32_t edgeIndices[VOXEL_HIGHLIGHT_EDGE_COUNT][2] =
	{
		{ 0, 1 },
		{ 1, 2 },
		{ 2, 3 },
		{ 3, 0 },

		{ 4, 5 },
		{ 5, 6 },
		{ 6, 7 },
		{ 7, 4 },

		{ 0, 4 },
		{ 1, 5 },
		{ 2, 6 },
		{ 3, 7 }
	};

	for (uint32_t edgeIndex = 0;
		edgeIndex < VOXEL_HIGHLIGHT_EDGE_COUNT;
		++edgeIndex)
	{
		indices.push_back(
			edgeIndices[edgeIndex][0]);

		indices.push_back(
			edgeIndices[edgeIndex][1]);
	}
}

static glm::mat4 getVoxelHighlightModelMatrix(
	const VoxelRaycastHit& target,
	const ChunkCoord& renderOriginChunk)
{
	const glm::vec3 voxelMin =
		getChunkRelativePosition(
			target.chunk,
			renderOriginChunk) +
		getVoxelLocalMin(
			target.voxel);

	glm::mat4 model =
		glm::translate(
			glm::mat4(1.0f),
			voxelMin);

	model =
		glm::scale(
			model,
			glm::vec3(VOXEL_SIZE_METERS));

	return model;
}

/***********************************************************
* Voxel Highlight Lifecycle
************************************************************/

bool initializeVoxelHighlight(
	VoxelHighlight& highlight)
{
	assert(highlight.mesh.vertexArray == 0);
	assert(highlight.mesh.vertexBuffer == 0);
	assert(highlight.mesh.indexBuffer == 0);

	std::vector<ColoredVertex> vertices = {};
	std::vector<uint32_t> indices = {};

	buildVoxelHighlightCpuMesh(
		vertices,
		indices);

	if (!createColoredGpuMesh(
		highlight.mesh,
		vertices.data(),
		static_cast<uint32_t>(vertices.size()),
		indices.data(),
		static_cast<uint32_t>(indices.size()),
		GpuPrimitiveType::Lines))
	{
		shutdownVoxelHighlight(highlight);
		return false;
	}

	return true;
}

void shutdownVoxelHighlight(
	VoxelHighlight& highlight)
{
	destroyGpuMesh(highlight.mesh);

	highlight = {};
}

/***********************************************************
* Voxel Highlight Rendering
************************************************************/

void renderVoxelHighlight(
	const VoxelHighlight& highlight,
	const Renderer& renderer,
	const VoxelRaycastHit& target,
	const ChunkCoord& renderOriginChunk,
	const glm::mat4& viewProjection,
	float timeSeconds)
{
	if (!target.hit ||
		highlight.mesh.vertexArray == 0 ||
		highlight.mesh.indexCount == 0)
	{
		return;
	}

	const glm::mat4 model =
		getVoxelHighlightModelMatrix(
			target,
			renderOriginChunk);

	renderVoxelHighlightMesh(
		renderer,
		highlight.mesh,
		model,
		viewProjection,
		timeSeconds);
}
