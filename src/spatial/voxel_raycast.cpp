
///////////////////////////////////////////////////////////////////////////////
// spatial/voxel_raycast.cpp
// =========================
//
// Implements voxel-grid traversal using 3D DDA and
// caller-provided intersection testing.
//
///////////////////////////////////////////////////////////////////////////////

#include "spatial/voxel_raycast.h"

#include "spatial/spatial_constants.h"
#include "surface_map/surface_map.h"

#include <glm/geometric.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>

/***********************************************************
* Voxel Raycasting
************************************************************/

VoxelRaycastHit raycastVoxels(
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters,
	VoxelRaycastTest test,
	void* userData)
{
	VoxelRaycastHit result = {};

	assert(isWorldPositionCanonical(origin));
	assert(maxDistanceMeters >= 0.0f);
	assert(test != nullptr);

	const float directionLength =
		glm::length(direction);

	assert(std::isfinite(directionLength));

	if (directionLength <= 0.0f ||
		maxDistanceMeters <= 0.0f ||
		test == nullptr)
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
		//--------------------------------------------------
		// Resolve Current Voxel
		//--------------------------------------------------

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

		//--------------------------------------------------
		// Calculate Voxel Exit Distance
		//--------------------------------------------------

		const float nextDistance =
			std::min(
				nextBoundaryDistance.x,
				std::min(
					nextBoundaryDistance.y,
					nextBoundaryDistance.z));

		const float exitDistance =
			std::min(
				nextDistance,
				maxDistanceMeters);

		//--------------------------------------------------
		// Test Candidate Voxel
		//--------------------------------------------------

		VoxelRaycastCandidate candidate = {};

		candidate.chunk = voxelPosition.chunk;
		candidate.voxel = voxelCoord;
		candidate.entryDistanceMeters = entryDistance;
		candidate.exitDistanceMeters = exitDistance;

		float hitDistance = 0.0f;

		if (test(
			candidate,
			origin,
			rayDirection,
			hitDistance,
			userData))
		{
			assert(std::isfinite(hitDistance));
			assert(hitDistance >= entryDistance);
			assert(hitDistance <= exitDistance);

			if (std::isfinite(hitDistance) &&
				hitDistance >= entryDistance &&
				hitDistance <= exitDistance)
			{
				result.hit = true;
				result.chunk = candidate.chunk;
				result.voxel = candidate.voxel;
				result.distanceMeters = hitDistance;

				return result;
			}
		}

		//--------------------------------------------------
		// Advance DDA Traversal
		//--------------------------------------------------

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

/***********************************************************
* Surface Voxel Raycasting (Compatibility)
************************************************************/

namespace
{
	struct SurfaceVoxelRaycastContext
	{
		const SurfaceMap* surfaceMap = nullptr;
	};
}

static bool testSurfaceVoxel(
	const VoxelRaycastCandidate& candidate,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float& hitDistanceMeters,
	void* userData)
{
	(void)origin;
	(void)direction;

	assert(userData != nullptr);

	const SurfaceVoxelRaycastContext& context =
		*static_cast<const SurfaceVoxelRaycastContext*>(
			userData);

	if (!containsSurfaceVoxel(
		*context.surfaceMap,
		candidate.chunk,
		candidate.voxel))
	{
		return false;
	}

	hitDistanceMeters =
		candidate.entryDistanceMeters;

	return true;
}

VoxelRaycastHit raycastSurfaceVoxels(
	const SurfaceMap& surfaceMap,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters)
{
	SurfaceVoxelRaycastContext context = {};
	context.surfaceMap = &surfaceMap;

	return raycastVoxels(
		origin,
		direction,
		maxDistanceMeters,
		testSurfaceVoxel,
		&context);
}
