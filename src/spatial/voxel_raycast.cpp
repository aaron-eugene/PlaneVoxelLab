///////////////////////////////////////////////////////////////////////////////
// spatial/voxel_raycast.cpp
// =========================
//
// Implements voxel-grid traversal using 3D DDA.
//
///////////////////////////////////////////////////////////////////////////////

#include "spatial/voxel_raycast.h"

#include "spatial/spatial_constants.h"
#include "surface_map/surface_map.h"

#include <glm/geometric.hpp>
#include <glm/vec3.hpp>

#include <cassert>
#include <cmath>
#include <limits>

/***********************************************************
* Surface Voxel Raycasting
************************************************************/

VoxelRaycastHit raycastSurfaceVoxels(
	const SurfaceMap& surfaceMap,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters)
{
	VoxelRaycastHit result = {};

	assert(isWorldPositionCanonical(origin));
	assert(maxDistanceMeters >= 0.0f);

	const float directionLength =
		glm::length(direction);

	assert(std::isfinite(directionLength));

	if (directionLength <= 0.0f ||
		maxDistanceMeters <= 0.0f)
	{
		return result;
	}

	const glm::vec3 rayDirection =
		direction / directionLength;

	const glm::vec3 rayOrigin =
		origin.localPosition;

	const VoxelCoord originVoxel =
		getVoxelCoordFromWorldPosition(origin);

	glm::ivec3 voxel =
		glm::ivec3(
			originVoxel.x,
			originVoxel.y,
			originVoxel.z);

	glm::ivec3 step = {};
	glm::vec3 nextBoundaryDistance = {};
	glm::vec3 stepDistance = {};

	constexpr float infinity =
		std::numeric_limits<float>::infinity();

	//--------------------------------------------------
	// Initialize DDA Traversal
	//--------------------------------------------------

	for (int axis = 0; axis < 3; ++axis)
	{
		const float component =
			rayDirection[axis];

		if (component == 0.0f)
		{
			step[axis] = 0;
			nextBoundaryDistance[axis] = infinity;
			stepDistance[axis] = infinity;

			continue;
		}

		step[axis] =
			component > 0.0f ? 1 : -1;

		// A ray starting exactly on a grid boundary
		// belongs to the cell in its travel direction.
		if (step[axis] < 0 &&
			rayOrigin[axis] ==
			static_cast<float>(voxel[axis]) *
			VOXEL_SIZE_METERS)
		{
			--voxel[axis];
		}

		const float nextBoundary =
			static_cast<float>(
				voxel[axis] +
				(step[axis] > 0 ? 1 : 0)) *
			VOXEL_SIZE_METERS;

		nextBoundaryDistance[axis] =
			(nextBoundary - rayOrigin[axis]) /
			component;

		stepDistance[axis] =
			VOXEL_SIZE_METERS /
			std::abs(component);
	}

	//--------------------------------------------------
	// Traverse Voxels
	//--------------------------------------------------

	float entryDistance = 0.0f;

	while (entryDistance <= maxDistanceMeters)
	{
		const glm::vec3 voxelCenter =
			(glm::vec3(voxel) +
				glm::vec3(0.5f)) *
			VOXEL_SIZE_METERS;

		const WorldPosition voxelPosition =
			makeWorldPosition(
				origin.chunk,
				voxelCenter);

		const VoxelCoord voxelCoord =
			getVoxelCoordFromWorldPosition(
				voxelPosition);

		if (containsSurfaceVoxel(
			surfaceMap,
			voxelPosition.chunk,
			voxelCoord))
		{
			result.hit = true;
			result.chunk = voxelPosition.chunk;
			result.voxel = voxelCoord;
			result.distanceMeters = entryDistance;

			return result;
		}

		const float nextDistance =
			std::min(
				nextBoundaryDistance.x,
				std::min(
					nextBoundaryDistance.y,
					nextBoundaryDistance.z));

		if (nextDistance > maxDistanceMeters ||
			!std::isfinite(nextDistance))
		{
			break;
		}

		// Advance all axes that share the nearest
		// boundary. This handles edges and corners
		// without visiting zero-length intersections.
		for (int axis = 0; axis < 3; ++axis)
		{
			if (nextBoundaryDistance[axis] <=
				nextDistance)
			{
				voxel[axis] += step[axis];

				nextBoundaryDistance[axis] +=
					stepDistance[axis];
			}
		}

		entryDistance = nextDistance;
	}

	return result;
}
