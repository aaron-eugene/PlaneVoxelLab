///////////////////////////////////////////////////////////////////////////////
// spatial/voxel_raycast.h
// =======================
//
// Declares voxel-grid raycasting against discovered surface voxels.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "spatial/spatial_coordinates.h"

#include <glm/vec3.hpp>

struct SurfaceMap;

/***********************************************************
* Voxel Raycast Types
************************************************************/

struct VoxelRaycastHit
{
	bool hit = false;

	ChunkCoord chunk = {};
	VoxelCoord voxel = {};

	float distanceMeters = 0.0f;
};

/***********************************************************
* Surface Voxel Raycasting
************************************************************/

VoxelRaycastHit raycastSurfaceVoxels(
	const SurfaceMap& surfaceMap,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters);