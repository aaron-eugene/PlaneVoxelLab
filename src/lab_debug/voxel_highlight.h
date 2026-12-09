///////////////////////////////////////////////////////////////////////////////
// lab_debug/voxel_highlight.h
// ===========================
//
// Declares GPU resources and rendering for a pulsing voxel
// selection wireframe.
//
// The highlight uses a reusable unit-cube mesh positioned at
// the targeted voxel. This module does not perform raycasting.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "renderer/gpu_mesh.h"
#include "spatial/spatial_coordinates.h"
#include "spatial/voxel_raycast.h"

#include <glm/mat4x4.hpp>

struct Renderer;

/***********************************************************
* Voxel Highlight Types
************************************************************/

struct VoxelHighlight
{
	GpuMesh mesh = {};
};

/***********************************************************
* Voxel Highlight Lifecycle
************************************************************/

bool initializeVoxelHighlight(
	VoxelHighlight& highlight);

void shutdownVoxelHighlight(
	VoxelHighlight& highlight);

/***********************************************************
* Voxel Highlight Rendering
************************************************************/

void renderVoxelHighlight(
	const VoxelHighlight& highlight,
	const Renderer& renderer,
	const VoxelRaycastHit& target,
	const ChunkCoord& renderOriginChunk,
	const glm::mat4& viewProjection,
	float timeSeconds);
