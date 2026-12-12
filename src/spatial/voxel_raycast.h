
///////////////////////////////////////////////////////////////////////////////
// spatial/voxel_raycast.h
// =======================
//
// Declares voxel-grid ray traversal and callback-based
// intersection testing.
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

struct VoxelRaycastCandidate
{
	ChunkCoord chunk = {};
	VoxelCoord voxel = {};

	float entryDistanceMeters = 0.0f;
	float exitDistanceMeters = 0.0f;
};

using VoxelRaycastTest = bool (*)(
	const VoxelRaycastCandidate& candidate,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float& hitDistanceMeters,
	void* userData);

/***********************************************************
* Voxel Raycasting
************************************************************/

VoxelRaycastHit raycastVoxels(
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters,
	VoxelRaycastTest test,
	void* userData);

/***********************************************************
* Surface Voxel Raycasting (Compatibility)
************************************************************/

VoxelRaycastHit raycastSurfaceVoxels(
	const SurfaceMap& surfaceMap,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters);
