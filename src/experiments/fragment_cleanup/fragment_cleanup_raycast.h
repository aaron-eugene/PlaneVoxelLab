///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_raycast.h
// ========================================================
//
// Declares voxel-accelerated raycasting against Fragment Cleanup
// render triangles.
//
// Returns the voxel owning the nearest intersected surface.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "spatial/voxel_raycast.h"

struct FragmentCleanupExperiment;

/***********************************************************
* Fragment Cleanup Raycasting
************************************************************/

VoxelRaycastHit raycastFragmentCleanup(
	const FragmentCleanupExperiment& experiment,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters);
