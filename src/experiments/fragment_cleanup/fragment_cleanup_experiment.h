///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_experiment.h
// ==========================================================
//
// Declares the fragment cleanup terrain experiment, including CPU/GPU
// mesh ownership, surface topology, rendering, and debug state.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "experiments/fragment_cleanup/fragment_cleanup_builder.h"
#include "experiments/fragment_cleanup/fragment_cleanup_cross_chunk.h"
#include "experiments/fragment_cleanup/debug/fragment_cleanup_debug.h"
#include "renderer/gpu_material_weights.h"
#include "renderer/gpu_mesh.h"
#include "renderer/gpu_surface_normals.h"
#include "renderer/surface_shader.h"
#include "spatial/spatial_coordinates.h"

#include <cstdint>
#include <vector>

struct LabWorld;
struct Renderer;
struct StandardRenderSettings;
struct TerrainEdits;
struct TerrainRenderResources;

/***********************************************************
* Fragment Cleanup Experiment Types
************************************************************/

struct FragmentCleanupRenderMesh
{
	ChunkCoord coord = {};

	FragmentCleanupMesh cpuMesh = {};
	GpuMesh gpuMesh = {};

	GpuSurfaceNormalBuffer smoothNormals = {};
	bool hasSmoothNormals = false;

	GpuMaterialWeightBuffer materialWeights = {};
};

struct FragmentCleanupExperiment
{
	std::vector<FragmentCleanupRenderMesh> meshes = {};

	GpuSurfaceNormalGenerator normalGenerator = {};
	SurfaceRenderSettings surfaceSettings = {};

	std::vector<FragmentCleanupCrossChunkConnection>
		crossChunkConnections = {};

	FragmentCleanupDebugState debug = {};
};

/***********************************************************
* Fragment Cleanup Material Weights
************************************************************/

bool updateFragmentCleanupMaterialWeights(
	FragmentCleanupExperiment& experiment);

/***********************************************************
* Fragment Cleanup Lifecycle
************************************************************/

bool initializeFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment,
	const LabWorld& world,
	const TerrainEdits& edits);

void shutdownFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment);

/***********************************************************
* Fragment Cleanup Update
************************************************************/

void updateFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment);

/***********************************************************
* Fragment Cleanup Mesh Rebuilding
************************************************************/

bool rebuildFragmentCleanupExperiment(
	FragmentCleanupExperiment& experiment,
	const LabWorld& world,
	const TerrainEdits& edits);

/***********************************************************
* Fragment Cleanup Rendering
************************************************************/

void renderFragmentCleanupExperiment(
	const FragmentCleanupExperiment& experiment,
	const Renderer& renderer,
	const StandardRenderSettings& renderSettings,
	const TerrainRenderResources& terrainRenderResources,
	const ChunkCoord& renderOriginChunk,
	const glm::mat4& viewProjection);
