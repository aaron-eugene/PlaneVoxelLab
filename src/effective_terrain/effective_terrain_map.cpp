
///////////////////////////////////////////////////////////////////////////////
// effective_terrain/effective_terrain_map.cpp
// ===========================================
//
// Builds the current terrain surface candidates from base surface
// discovery and terrain excavation overrides.
//
// Each surviving voxel may contain an original density crossing,
// excavation-exposed faces, or both.
//
// This module does not generate geometry or modify terrain edits.
//
///////////////////////////////////////////////////////////////////////////////

#include "effective_terrain/effective_terrain_map.h"

#include "chunk/chunk.h"
#include "geometry/voxel_topology.h"
#include "spatial/spatial_constants.h"
#include "spatial/spatial_coordinates.h"
#include "surface_map/surface_map.h"
#include "terrain_edit/terrain_edit.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

/***********************************************************
* Local Helpers
************************************************************/

static bool getAdjacentChunkCoord(
	ChunkCoord& adjacentCoord,
	const ChunkCoord& coord,
	const VoxelFaceNeighborOffset& offset)
{
	const int64_t x =
		static_cast<int64_t>(coord.x) + offset.x;

	const int64_t y =
		static_cast<int64_t>(coord.y) + offset.y;

	const int64_t z =
		static_cast<int64_t>(coord.z) + offset.z;

	if (x < std::numeric_limits<int32_t>::min() ||
		x > std::numeric_limits<int32_t>::max() ||
		y < std::numeric_limits<int32_t>::min() ||
		y > std::numeric_limits<int32_t>::max() ||
		z < std::numeric_limits<int32_t>::min() ||
		z > std::numeric_limits<int32_t>::max())
	{
		return false;
	}

	adjacentCoord =
	{
		static_cast<int32_t>(x),
		static_cast<int32_t>(y),
		static_cast<int32_t>(z)
	};

	return true;
}

static void gatherAdjacentEditChunks(
	std::array<const TerrainEditChunk*, VOXEL_FACE_COUNT>& adjacentEdits,
	const TerrainEdits& edits,
	const ChunkCoord& coord)
{
	for (uint32_t faceIndex = 0;
		faceIndex < VOXEL_FACE_COUNT;
		++faceIndex)
	{
		const VoxelFaceNeighborOffset offset =
			getVoxelFaceNeighborOffset(faceIndex);

		ChunkCoord adjacentCoord = {};

		if (!getAdjacentChunkCoord(
			adjacentCoord,
			coord,
			offset))
		{
			adjacentEdits[faceIndex] = nullptr;
			continue;
		}

		adjacentEdits[faceIndex] =
			findTerrainEditChunk(
				edits,
				adjacentCoord);
	}
}

static bool isNeighborExcavated(
	const TerrainEditChunk* currentEdits,
	const std::array<const TerrainEditChunk*, VOXEL_FACE_COUNT>& adjacentEdits,
	const VoxelCoord& voxelCoord,
	uint32_t faceIndex)
{
	assert(faceIndex < VOXEL_FACE_COUNT);

	const VoxelFaceNeighborOffset offset =
		getVoxelFaceNeighborOffset(faceIndex);

	int32_t x =
		static_cast<int32_t>(voxelCoord.x) + offset.x;

	int32_t y =
		static_cast<int32_t>(voxelCoord.y) + offset.y;

	int32_t z =
		static_cast<int32_t>(voxelCoord.z) + offset.z;

	const TerrainEditChunk* neighborEdits =
		currentEdits;

	if (x < 0 || x >= static_cast<int32_t>(CHUNK_SIZE) ||
		y < 0 || y >= static_cast<int32_t>(CHUNK_SIZE) ||
		z < 0 || z >= static_cast<int32_t>(CHUNK_SIZE))
	{
		neighborEdits =
			adjacentEdits[faceIndex];

		if (x < 0)
		{
			x += CHUNK_SIZE;
		}
		else if (x >= static_cast<int32_t>(CHUNK_SIZE))
		{
			x -= CHUNK_SIZE;
		}

		if (y < 0)
		{
			y += CHUNK_SIZE;
		}
		else if (y >= static_cast<int32_t>(CHUNK_SIZE))
		{
			y -= CHUNK_SIZE;
		}

		if (z < 0)
		{
			z += CHUNK_SIZE;
		}
		else if (z >= static_cast<int32_t>(CHUNK_SIZE))
		{
			z -= CHUNK_SIZE;
		}
	}

	if (neighborEdits == nullptr)
	{
		return false;
	}

	const VoxelCoord neighborCoord =
	{
		static_cast<uint32_t>(x),
		static_cast<uint32_t>(y),
		static_cast<uint32_t>(z)
	};

	return isVoxelExcavated(
		*neighborEdits,
		neighborCoord);
}

static void buildEffectiveTerrainChunk(
	EffectiveTerrainChunk& effectiveChunk,
	const Chunk& chunk,
	const SurfaceMap& surfaceMap,
	const TerrainEdits& edits)
{
	effectiveChunk = {};
	effectiveChunk.coord = chunk.coord;

	//--------------------------------------------------
	// Gather Base Density Crossings
	//--------------------------------------------------

	std::array<bool, CHUNK_VOXEL_COUNT> densityCrossings = {};

	const DiscoveredSurfaceChunk* surfaceChunk =
		findSurfaceChunk(
			surfaceMap,
			chunk.coord);

	if (surfaceChunk != nullptr)
	{
		effectiveChunk.voxels.reserve(
			surfaceChunk->voxels.size());

		for (const SurfaceVoxel& surfaceVoxel :
			surfaceChunk->voxels)
		{
			const uint32_t index =
				getVoxelIndexInChunk(
					surfaceVoxel.coord);

			densityCrossings[index] = true;
		}
	}

	//--------------------------------------------------
	// Gather Current and Adjacent Edit Chunks
	//--------------------------------------------------

	const TerrainEditChunk* currentEdits =
		findTerrainEditChunk(
			edits,
			chunk.coord);

	std::array<const TerrainEditChunk*, VOXEL_FACE_COUNT>
		adjacentEdits = {};

	gatherAdjacentEditChunks(
		adjacentEdits,
		edits,
		chunk.coord);

	//--------------------------------------------------
	// Build Effective Voxel Records
	//--------------------------------------------------

	for (uint32_t voxelZ = 0;
		voxelZ < CHUNK_SIZE;
		++voxelZ)
	{
		for (uint32_t voxelX = 0;
			voxelX < CHUNK_SIZE;
			++voxelX)
		{
			for (uint32_t voxelY = 0;
				voxelY < CHUNK_SIZE;
				++voxelY)
			{
				const VoxelCoord voxelCoord =
				{
					voxelX,
					voxelY,
					voxelZ
				};

				if (currentEdits != nullptr &&
					isVoxelExcavated(
						*currentEdits,
						voxelCoord))
				{
					continue;
				}

				EffectiveTerrainVoxel effectiveVoxel = {};
				effectiveVoxel.coord = voxelCoord;

				const uint32_t voxelIndex =
					getVoxelIndexInChunk(
						voxelCoord);

				effectiveVoxel.hasDensityCrossing =
					densityCrossings[voxelIndex];

				//--------------------------------------------------
				// Excavation Exposure
				//--------------------------------------------------

				for (uint32_t faceIndex = 0;
					faceIndex < VOXEL_FACE_COUNT;
					++faceIndex)
				{
					if (isNeighborExcavated(
						currentEdits,
						adjacentEdits,
						voxelCoord,
						faceIndex))
					{
						effectiveVoxel.excavationFaceMask |=
							static_cast<uint8_t>(
								1u << faceIndex);
					}
				}

				if (!effectiveVoxel.hasDensityCrossing &&
					effectiveVoxel.excavationFaceMask == 0)
				{
					continue;
				}

				effectiveChunk.voxels.push_back(
					effectiveVoxel);
			}
		}
	}
}

/***********************************************************
* Effective Terrain Lifecycle
************************************************************/

void clearEffectiveTerrainMap(
	EffectiveTerrainMap& terrainMap)
{
	terrainMap = {};
}

/***********************************************************
* Effective Terrain Rebuild
************************************************************/

void rebuildEffectiveTerrainMap(
	EffectiveTerrainMap& terrainMap,
	const std::vector<Chunk>& chunks,
	const SurfaceMap& surfaceMap,
	const TerrainEdits& edits)
{
	clearEffectiveTerrainMap(
		terrainMap);

	terrainMap.chunks.reserve(
		chunks.size());

	for (const Chunk& chunk : chunks)
	{
		EffectiveTerrainChunk effectiveChunk = {};

		buildEffectiveTerrainChunk(
			effectiveChunk,
			chunk,
			surfaceMap,
			edits);

		if (effectiveChunk.voxels.empty())
		{
			continue;
		}

		terrainMap.chunks.push_back(
			std::move(effectiveChunk));
	}
}
