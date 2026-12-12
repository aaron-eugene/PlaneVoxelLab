///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_experiment.cpp
// ============================================================
//
// Implements fragment cleanup terrain construction, surface topology,
// GPU resource management, rendering, and experiment lifecycle.
//
///////////////////////////////////////////////////////////////////////////////

#include "experiments/fragment_cleanup/fragment_cleanup_experiment.h"

#include "chunk/chunk.h"
#include "effective_terrain/effective_terrain_map.h"
#include "experiments/fragment_cleanup/fragment_cleanup_adjacency.h"
#include "experiments/fragment_cleanup/fragment_cleanup_cross_chunk.h"
#include "experiments/fragment_cleanup/debug/fragment_cleanup_debug.h"
#include "geometry/voxel_topology.h"
#include "lab_world/lab_world.h"
#include "renderer/gpu_mesh.h"
#include "renderer/gpu_noise_domain.h"
#include "renderer/gpu_surface_normals.h"
#include "renderer/renderer.h"
#include "renderer/standard_render_settings.h"
#include "surface_map/surface_map.h"
#include "terrain_edit/terrain_edit.h"
#include "terrain_render/terrain_render_resources.h"

#include <glm/ext/matrix_transform.hpp>

#include <cassert>
#include <cstdint>
#include <limits>
#include <utility>

#if defined(PVL_ENABLE_EXPERIMENT_VALIDATION)
#include "experiments/fragment_cleanup/debug/fragment_cleanup_validation.h"
#endif

#if defined(PVL_ENABLE_EXPERIMENT_VALIDATION) && defined(NDEBUG)
#error Experiment validation requires assertions to be enabled.
#endif

/***********************************************************
* Render-Mesh Helpers
************************************************************/

static void destroyFragmentCleanupRenderMesh(
	FragmentCleanupRenderMesh& renderMesh)
{
	destroyGpuSurfaceNormalBuffer(
		renderMesh.smoothNormals);

	destroyGpuMesh(
		renderMesh.gpuMesh);

	renderMesh = {};
}

static void destroyFragmentCleanupExperimentMeshes(
	FragmentCleanupExperiment& experiment)
{
	experiment.crossChunkConnections.clear();
	
	for (FragmentCleanupRenderMesh& renderMesh :
		experiment.meshes)
	{
		destroyFragmentCleanupRenderMesh(
			renderMesh);
	}

	experiment.meshes.clear();

	experiment.debug.stats = {};
}

static bool uploadFragmentCleanupRenderMesh(
	FragmentCleanupRenderMesh& renderMesh)
{
	assert(renderMesh.gpuMesh.vertexArray == 0);
	assert(renderMesh.gpuMesh.vertexBuffer == 0);
	assert(renderMesh.gpuMesh.indexBuffer == 0);

	assert(renderMesh.smoothNormals.handle == 0);
	assert(!renderMesh.hasSmoothNormals);

	assert(
		renderMesh.cpuMesh.vertices.empty() ==
		renderMesh.cpuMesh.indices.empty());

	if (renderMesh.cpuMesh.vertices.empty())
	{
		return true;
	}

	assert(
		renderMesh.cpuMesh.vertices.size() <=
		std::numeric_limits<uint32_t>::max());

	assert(
		renderMesh.cpuMesh.indices.size() <=
		std::numeric_limits<uint32_t>::max());

	const uint32_t vertexCount =
		static_cast<uint32_t>(
			renderMesh.cpuMesh.vertices.size());

	const uint32_t indexCount =
		static_cast<uint32_t>(
			renderMesh.cpuMesh.indices.size());

	return createStandardGpuMesh(
		renderMesh.gpuMesh,
		renderMesh.cpuMesh.vertices.data(),
		vertexCount,
		renderMesh.cpuMesh.indices.data(),
		indexCount,
		GpuPrimitiveType::Triangles);
}

static bool generateFragmentCleanupSphereNormals(
	FragmentCleanupRenderMesh& renderMesh,
	const GpuSurfaceNormalGenerator& generator,
	const SphereDensityField& sphere)
{
	assert(renderMesh.gpuMesh.vertexArray != 0);
	assert(renderMesh.gpuMesh.vertexBuffer != 0);
	assert(renderMesh.gpuMesh.vertexCount > 0);

	assert(renderMesh.smoothNormals.handle == 0);
	assert(!renderMesh.hasSmoothNormals);

	const uint32_t vertexCount =
		renderMesh.gpuMesh.vertexCount;

	if (!createGpuSurfaceNormalBuffer(
		renderMesh.smoothNormals,
		vertexCount))
	{
		return false;
	}

	generateGpuSphereSurfaceNormals(
		generator,
		renderMesh.gpuMesh,
		renderMesh.smoothNormals,
		renderMesh.coord,
		sphere);

	attachGpuMeshSmoothNormals(
		renderMesh.gpuMesh,
		renderMesh.smoothNormals.handle);

	renderMesh.hasSmoothNormals = true;

	return true;
}

static bool generateFragmentCleanupHeightmapNormals(
	FragmentCleanupRenderMesh& renderMesh,
	const GpuSurfaceNormalGenerator& generator)
{
	assert(renderMesh.gpuMesh.vertexArray != 0);
	assert(renderMesh.gpuMesh.vertexBuffer != 0);
	assert(renderMesh.gpuMesh.vertexCount > 0);

	assert(renderMesh.smoothNormals.handle == 0);
	assert(!renderMesh.hasSmoothNormals);

	if (!createGpuSurfaceNormalBuffer(
		renderMesh.smoothNormals,
		renderMesh.gpuMesh.vertexCount))
	{
		return false;
	}

	generateGpuHeightmapSurfaceNormals(
		generator,
		renderMesh.gpuMesh,
		renderMesh.smoothNormals,
		renderMesh.coord);

	attachGpuMeshSmoothNormals(
		renderMesh.gpuMesh,
		renderMesh.smoothNormals.handle);

	renderMesh.hasSmoothNormals = true;

	return true;
}

/***********************************************************
* Mesh Building Helpers
************************************************************/

static void buildEffectiveTetrahedraMesh(
	FragmentCleanupMesh& mesh,
	const Chunk& chunk,
	const EffectiveTerrainChunk& effectiveChunk)
{
	clearFragmentCleanupMesh(mesh);

	for (const EffectiveTerrainVoxel& voxel :
		effectiveChunk.voxels)
	{
		//--------------------------------------------------
		// Begin Voxel Geometry
		//--------------------------------------------------

		const uint32_t firstIndex =
			static_cast<uint32_t>(
				mesh.indices.size());

		//--------------------------------------------------
		// Density-Derived Surface
		//--------------------------------------------------

		if (voxel.hasDensityCrossing)
		{
			appendFragmentCleanupVoxel(
				mesh,
				chunk,
				voxel.coord);
		}

		//--------------------------------------------------
		// Excavation-Exposed Faces
		//--------------------------------------------------

		for (uint32_t faceIndex = 0;
			faceIndex < VOXEL_FACE_COUNT;
			++faceIndex)
		{
			const uint8_t faceBit =
				static_cast<uint8_t>(
					1u << faceIndex);

			if ((voxel.excavationFaceMask &
				faceBit) == 0)
			{
				continue;
			}

			appendFragmentCleanupExposedFace(
				mesh,
				chunk,
				voxel.coord,
				faceIndex);
		}

		//--------------------------------------------------
		// Record Voxel Geometry Range
		//--------------------------------------------------

		const uint32_t indexCount =
			static_cast<uint32_t>(
				mesh.indices.size()) - firstIndex;

		if (indexCount > 0)
		{
			FragmentCleanupVoxelRange voxelRange = {};

			voxelRange.coord = voxel.coord;
			voxelRange.firstIndex = firstIndex;
			voxelRange.indexCount = indexCount;

			mesh.voxelRanges.push_back(
				voxelRange);
		}
	}
}

/***********************************************************
* GPU Heightmap Configuration
************************************************************/

static bool prepareFragmentCleanupGpuHeightmap(
	const HeightmapDensityField& heightmap,
	GpuHeightmapNoiseConfiguration& configuration)
{
	const GpuNoiseDomain domain =
		getFullGpuNoiseDomain();

	const GpuNoiseDomainResult result =
		prepareGpuHeightmapNoiseConfiguration(
			heightmap,
			domain,
			configuration);

	if (result.failure != GpuNoiseDomainFailure::None)
	{
		std::printf(
			"Unsupported GPU heightmap configuration.\n"
			"  Octave: %u\n"
			"  Reason: %s\n",
			result.failedOctave,
			getGpuNoiseDomainFailureDescription(
				result.failure));

		assert(false &&
			"Unsupported GPU heightmap configuration");

		return false;
	}

	return true;
}

/***********************************************************
* Fragment Cleanup Lifecycle
************************************************************/

bool initializeFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment,
	const LabWorld& world,
	const EffectiveTerrainMap& effectiveTerrainMap)
{
	assert(experiment.meshes.empty());
	assert(experiment.normalGenerator.sphere.program.handle == 0);

	experiment = {};

	if (!initializeGpuSurfaceNormalGenerator(
		experiment.normalGenerator))
	{
		shutdownFragmentCleanupExperiment(
			experiment);

		return false;
	}

	if (!rebuildFragmentCleanupExperiment(
		experiment,
		world,
		effectiveTerrainMap))
	{
		shutdownFragmentCleanupExperiment(
			experiment);

		return false;
	}

	return true;
}

void shutdownFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment)
{
	destroyFragmentCleanupExperimentMeshes(
		experiment);

	shutdownGpuSurfaceNormalGenerator(
		experiment.normalGenerator);

	experiment = {};
}

/***********************************************************
* Fragment Cleanup Update
************************************************************/

void updateFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment)
{
#ifndef NDEBUG
	processFragmentCleanupDebugRequests(
		experiment);
#else
	(void)experiment;
#endif
}

/***********************************************************
* Fragment Cleanup Mesh Rebuilding
************************************************************/

static const Chunk* findExperimentChunk(
	const LabWorld& world,
	const ChunkCoord& coord)
{
	for (const Chunk& chunk : world.chunks)
	{
		if (chunk.coord.x == coord.x &&
			chunk.coord.y == coord.y &&
			chunk.coord.z == coord.z)
		{
			return &chunk;
		}
	}

	return nullptr;
}

bool rebuildFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment,
	const LabWorld& world,
	const EffectiveTerrainMap& effectiveTerrainMap)
{
	//--------------------------------------------------
	// Prepare GPU Heightmap Configuration
	//--------------------------------------------------

	GpuHeightmapNoiseConfiguration gpuHeightmap = {};

	if (world.densityField.userData ==
		&world.heightmapField)
	{
		if (!prepareFragmentCleanupGpuHeightmap(
			world.heightmapField,
			gpuHeightmap))
		{
			return false;
		}

		if (!prepareGpuHeightmapSurfaceNormals(
			experiment.normalGenerator,
			gpuHeightmap))
		{
			return false;
		}
	}

	//--------------------------------------------------
	// Clear Existing Meshes
	//--------------------------------------------------

	destroyFragmentCleanupExperimentMeshes(
		experiment);

	experiment.meshes.reserve(
		effectiveTerrainMap.chunks.size());

	//--------------------------------------------------
	// Build Chunk-Local CPU Meshes and Topology
	//--------------------------------------------------

	for (const EffectiveTerrainChunk& effectiveChunk :
		effectiveTerrainMap.chunks)
	{
		const Chunk* chunk =
			findExperimentChunk(
				world,
				effectiveChunk.coord);

		assert(chunk != nullptr);

		if (chunk == nullptr)
		{
			destroyFragmentCleanupExperimentMeshes(
				experiment);

			return false;
		}

		FragmentCleanupRenderMesh renderMesh = {};
		renderMesh.coord = effectiveChunk.coord;

		buildEffectiveTetrahedraMesh(
			renderMesh.cpuMesh,
			*chunk,
			effectiveChunk);

		if (!buildFragmentCleanupAdjacency(
			renderMesh.cpuMesh))
		{
			std::printf(
				"Failed to build fragment cleanup adjacency.\n"
				"  Chunk: %d, %d, %d\n",
				renderMesh.coord.x,
				renderMesh.coord.y,
				renderMesh.coord.z);

			destroyFragmentCleanupExperimentMeshes(
				experiment);

			return false;
		}

#if defined(PVL_ENABLE_EXPERIMENT_VALIDATION)
		validateFragmentCleanupAdjacency(
			renderMesh.cpuMesh);

		validateFragmentCleanupRenderMapping(
			renderMesh.cpuMesh);
#endif

		experiment.meshes.push_back(
			std::move(renderMesh));
	}

	//--------------------------------------------------
	// Build Cross-Chunk Surface Topology
	//--------------------------------------------------

	if (!buildFragmentCleanupCrossChunkConnections(
		experiment.crossChunkConnections,
		experiment.meshes))
	{
		std::printf(
			"Failed to build fragment cleanup "
			"cross-chunk connections.\n");

		destroyFragmentCleanupExperimentMeshes(
			experiment);

		return false;
	}

#if defined(PVL_ENABLE_EXPERIMENT_VALIDATION)
	validateFragmentCleanupCrossChunkConnections(
		experiment);
#endif

	//--------------------------------------------------
	// Upload GPU Meshes and Generate Surface Normals
	//--------------------------------------------------

	for (FragmentCleanupRenderMesh& renderMesh :
		experiment.meshes)
	{
		if (!uploadFragmentCleanupRenderMesh(
			renderMesh))
		{
			destroyFragmentCleanupExperimentMeshes(
				experiment);

			return false;
		}

		if (renderMesh.gpuMesh.vertexCount == 0)
		{
			continue;
		}

		if (world.densityField.userData ==
			&world.sphereField)
		{
			if (!generateFragmentCleanupSphereNormals(
				renderMesh,
				experiment.normalGenerator,
				world.sphereField))
			{
				destroyFragmentCleanupExperimentMeshes(
					experiment);

				return false;
			}
		}
		else if (world.densityField.userData ==
			&world.heightmapField)
		{
			if (!generateFragmentCleanupHeightmapNormals(
				renderMesh,
				experiment.normalGenerator))
			{
				destroyFragmentCleanupExperimentMeshes(
					experiment);

				return false;
			}
		}
	}

	//--------------------------------------------------
	// Apply Debug Visualization
	//--------------------------------------------------

#ifndef NDEBUG
	updateFragmentCleanupMaterialDebug(
		experiment);

	experiment.debug.requests = {};
#endif

	//--------------------------------------------------
	// Update Debug Statistics
	//--------------------------------------------------

	updateFragmentCleanupDebugStats(
		experiment);

	return true;
}

/***********************************************************
* Rendering Helpers
************************************************************/

static glm::mat4 getChunkModelMatrix(
	const ChunkCoord& chunkCoord,
	const ChunkCoord& renderOriginChunk)
{
	return glm::translate(
		glm::mat4(1.0f),
		getChunkRelativePosition(
			chunkCoord,
			renderOriginChunk));
}

/***********************************************************
* Fragment Cleanup Rendering
************************************************************/

void renderFragmentCleanupExperiment(
	const FragmentCleanupExperiment& experiment,
	const Renderer& renderer,
	const StandardRenderSettings& renderSettings,
	const TerrainRenderResources& terrainRenderResources,
	const ChunkCoord& renderOriginChunk,
	const glm::mat4& viewProjection)
{
	StandardRenderSettings experimentRenderSettings =
		renderSettings;

	experimentRenderSettings.shadingMode =
		StandardShadingMode::TexturedLit;

	for (const FragmentCleanupRenderMesh& renderMesh :
		experiment.meshes)
	{
		if (renderMesh.gpuMesh.vertexArray == 0 ||
			renderMesh.gpuMesh.indexCount == 0)
		{
			continue;
		}

		const glm::mat4 model =
			getChunkModelMatrix(
				renderMesh.coord,
				renderOriginChunk);

		if (renderMesh.hasSmoothNormals)
		{
			renderSurfaceMesh(
				renderer,
				renderMesh.gpuMesh,
				experiment.surfaceSettings,
				experimentRenderSettings,
				terrainRenderResources.tileAtlas,
				model,
				viewProjection);
		}
		else
		{
			renderStandardMesh(
				renderer,
				renderMesh.gpuMesh,
				experimentRenderSettings,
				terrainRenderResources.tileAtlas,
				model,
				viewProjection);
		}
	}
}
