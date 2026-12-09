///////////////////////////////////////////////////////////////////////////////
// lab_debug/voxel_selection.cpp
// =============================
//
// Implements camera-directed voxel targeting.
//
///////////////////////////////////////////////////////////////////////////////

#include "lab_debug/voxel_selection.h"

#include "surface_map/surface_map.h"

/***********************************************************
* Voxel Selection Update
************************************************************/

void updateLabVoxelSelection(
	VoxelSelection& selection,
	const SurfaceMap& surfaceMap,
	const WorldPosition& cameraPosition,
	const glm::vec3& cameraForward)
{
	selection.target =
		raycastSurfaceVoxels(
			surfaceMap,
			cameraPosition,
			cameraForward,
			selection.maxDistanceMeters);
}
