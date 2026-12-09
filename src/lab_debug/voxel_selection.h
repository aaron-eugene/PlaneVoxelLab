///////////////////////////////////////////////////////////////////////////////
// lab_debug/voxel_selection.h
// ===========================
//
// Defines shared voxel targeting state and updates the current target
// using a camera-directed raycast against discovered surface voxels.
//
// This module does not own terrain data, input state, or render resources.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "spatial/voxel_raycast.h"

struct SurfaceMap;
struct WorldMap;

/***********************************************************
* Voxel Selection Types
************************************************************/

struct VoxelSelection
{
	VoxelRaycastHit target = {};

	bool showHighlight = true;
	float maxDistanceMeters = 64.0f;
};

/***********************************************************
* Voxel Selection Update
************************************************************/

void updateLabVoxelSelection(
	VoxelSelection& selection,
	const SurfaceMap& surfaceMap,
	const WorldPosition& cameraPosition,
	const glm::vec3& cameraForward);