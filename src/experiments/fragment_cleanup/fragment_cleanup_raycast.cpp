///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_raycast.cpp
// ==========================================================
//
// Implements raycasting against voxel-owned Fragment Cleanup
// triangles using shared voxel DDA traversal.
//
///////////////////////////////////////////////////////////////////////////////

#include "experiments/fragment_cleanup/fragment_cleanup_raycast.h"

#include "experiments/fragment_cleanup/fragment_cleanup_experiment.h"
#include "spatial/spatial_coordinates.h"

#include <glm/geometric.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>

/***********************************************************
* Ray Intersection Constants
************************************************************/

static constexpr float RAY_TRIANGLE_EPSILON = 0.0000001f;
static constexpr float RAY_INTERVAL_EPSILON = 0.0001f;

/***********************************************************
* Mesh Lookup
************************************************************/

static const FragmentCleanupRenderMesh* findRaycastChunkMesh(
	const FragmentCleanupExperiment& experiment,
	const ChunkCoord& coord)
{
	for (const FragmentCleanupRenderMesh& renderMesh :
		experiment.meshes)
	{
		if (renderMesh.coord.x == coord.x &&
			renderMesh.coord.y == coord.y &&
			renderMesh.coord.z == coord.z)
		{
			return &renderMesh;
		}
	}

	return nullptr;
}

static bool isVoxelCoordLess(
	const VoxelCoord& a,
	const VoxelCoord& b)
{
	if (a.z != b.z)
	{
		return a.z < b.z;
	}

	if (a.x != b.x)
	{
		return a.x < b.x;
	}

	return a.y < b.y;
}

static const FragmentCleanupVoxelRange* findVoxelTriangleRange(
	const FragmentCleanupMesh& mesh,
	const VoxelCoord& coord)
{
	const auto it =
		std::lower_bound(
			mesh.voxelRanges.begin(),
			mesh.voxelRanges.end(),
			coord,
			[](const FragmentCleanupVoxelRange& range,
				const VoxelCoord& searchCoord)
			{
				return isVoxelCoordLess(
					range.coord,
					searchCoord);
			});

	if (it == mesh.voxelRanges.end())
	{
		return nullptr;
	}

	if (isVoxelCoordLess(coord, it->coord) ||
		isVoxelCoordLess(it->coord, coord))
	{
		return nullptr;
	}

	return &(*it);
}

/***********************************************************
* Ray-Triangle Intersection
************************************************************/

static bool intersectRayTriangle(
	const glm::vec3& rayOrigin,
	const glm::vec3& rayDirection,
	const glm::vec3& pointA,
	const glm::vec3& pointB,
	const glm::vec3& pointC,
	float& distance)
{
	const glm::vec3 edgeAB =
		pointB - pointA;

	const glm::vec3 edgeAC =
		pointC - pointA;

	const glm::vec3 p =
		glm::cross(
			rayDirection,
			edgeAC);

	const float determinant =
		glm::dot(
			edgeAB,
			p);

	// Two-sided intersection: reject only rays
	// parallel or nearly parallel to the triangle.
	if (std::abs(determinant) <=
		RAY_TRIANGLE_EPSILON)
	{
		return false;
	}

	const float inverseDeterminant =
		1.0f / determinant;

	const glm::vec3 t =
		rayOrigin - pointA;

	const float u =
		glm::dot(t, p) *
		inverseDeterminant;

	if (u < 0.0f || u > 1.0f)
	{
		return false;
	}

	const glm::vec3 q =
		glm::cross(
			t,
			edgeAB);

	const float v =
		glm::dot(
			rayDirection,
			q) *
		inverseDeterminant;

	if (v < 0.0f || u + v > 1.0f)
	{
		return false;
	}

	const float hitDistance =
		glm::dot(
			edgeAC,
			q) *
		inverseDeterminant;

	if (!std::isfinite(hitDistance) ||
		hitDistance < 0.0f)
	{
		return false;
	}

	distance = hitDistance;

	return true;
}


/***********************************************************
* Fragment Cleanup Raycast Context
************************************************************/
namespace
{
	struct FragmentCleanupRaycastContext
	{
		const FragmentCleanupExperiment* experiment = nullptr;
	};
}

/***********************************************************
* Candidate Triangle Intersection
************************************************************/

static bool testFragmentCleanupVoxel(
	const VoxelRaycastCandidate& candidate,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float& hitDistanceMeters,
	void* userData)
{
	assert(userData != nullptr);

	const FragmentCleanupRaycastContext& context =
		*static_cast<const FragmentCleanupRaycastContext*>(
			userData);

	assert(context.experiment != nullptr);

	//--------------------------------------------------
	// Find Chunk Geometry
	//--------------------------------------------------

	const FragmentCleanupRenderMesh* renderMesh =
		findRaycastChunkMesh(
			*context.experiment,
			candidate.chunk);

	if (renderMesh == nullptr)
	{
		return false;
	}

	const FragmentCleanupMesh& mesh =
		renderMesh->cpuMesh;

	//--------------------------------------------------
	// Find Voxel-Owned Triangles
	//--------------------------------------------------

	const FragmentCleanupVoxelRange* voxelRange =
		findVoxelTriangleRange(
			mesh,
			candidate.voxel);

	if (voxelRange == nullptr)
	{
		return false;
	}

	assert(voxelRange->indexCount % 3 == 0);

	assert(
		static_cast<size_t>(voxelRange->firstIndex) +
		voxelRange->indexCount <=
		mesh.indices.size());

	//--------------------------------------------------
	// Transform Ray Into Chunk-Local Coordinates
	//--------------------------------------------------

	const glm::vec3 rayOrigin =
		origin.localPosition -
		getChunkRelativePosition(
			candidate.chunk,
			origin.chunk);

	//--------------------------------------------------
	// Test Voxel Triangles
	//--------------------------------------------------

	bool foundHit = false;

	float nearestDistance =
		candidate.exitDistanceMeters;

	const uint32_t endIndex =
		voxelRange->firstIndex +
		voxelRange->indexCount;

	for (uint32_t index = voxelRange->firstIndex;
		index < endIndex;
		index += 3)
	{
		const uint32_t indexA =
			mesh.indices[index + 0];

		const uint32_t indexB =
			mesh.indices[index + 1];

		const uint32_t indexC =
			mesh.indices[index + 2];

		assert(indexA < mesh.vertices.size());
		assert(indexB < mesh.vertices.size());
		assert(indexC < mesh.vertices.size());

		const glm::vec3& pointA =
			mesh.vertices[indexA].position;

		const glm::vec3& pointB =
			mesh.vertices[indexB].position;

		const glm::vec3& pointC =
			mesh.vertices[indexC].position;

		float triangleDistance = 0.0f;

		if (!intersectRayTriangle(
			rayOrigin,
			direction,
			pointA,
			pointB,
			pointC,
			triangleDistance))
		{
			continue;
		}

		//--------------------------------------------------
		// Restrict Hit To Current DDA Interval
		//--------------------------------------------------

		if (triangleDistance <
			candidate.entryDistanceMeters -
			RAY_INTERVAL_EPSILON ||
			triangleDistance >
			candidate.exitDistanceMeters +
			RAY_INTERVAL_EPSILON)
		{
			continue;
		}

		const float acceptedDistance =
			std::clamp(
				triangleDistance,
				candidate.entryDistanceMeters,
				candidate.exitDistanceMeters);

		if (!foundHit ||
			acceptedDistance < nearestDistance)
		{
			nearestDistance = acceptedDistance;
			foundHit = true;
		}
	}

	if (!foundHit)
	{
		return false;
	}

	hitDistanceMeters = nearestDistance;

	return true;
}

/***********************************************************
* Fragment Cleanup Raycasting
************************************************************/

VoxelRaycastHit raycastFragmentCleanup(
	const FragmentCleanupExperiment& experiment,
	const WorldPosition& origin,
	const glm::vec3& direction,
	float maxDistanceMeters)
{
	FragmentCleanupRaycastContext context = {};
	context.experiment = &experiment;

	return raycastVoxels(
		origin,
		direction,
		maxDistanceMeters,
		testFragmentCleanupVoxel,
		&context);
}