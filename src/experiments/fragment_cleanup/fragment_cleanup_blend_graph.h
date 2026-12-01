///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_blend_graph.h
// ==========================================================
//
// Declares cached surface-vertex connectivity for material blending.
//
// The graph is derived from existing fragment cleanup topology and uses
// canonical world-space intersection identities.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include <cstdint>
#include <vector>

struct FragmentCleanupRenderMesh;

/***********************************************************
* Fragment Cleanup Blend Graph Types
************************************************************/

struct FragmentCleanupBlendGraphVertex
{
	uint32_t firstEdge = 0;
	uint32_t edgeCount = 0;
};

struct FragmentCleanupBlendGraphEdge
{
	uint32_t neighborVertexIndex = UINT32_MAX;
	float lengthMeters = 0.0f;
};

struct FragmentCleanupBlendTriangleVertices
{
	uint32_t indices[3] =
	{
		UINT32_MAX,
		UINT32_MAX,
		UINT32_MAX
	};
};

struct FragmentCleanupBlendGraph
{
	std::vector<FragmentCleanupBlendGraphVertex> vertices = {};
	std::vector<FragmentCleanupBlendGraphEdge> edges = {};

	std::vector<std::vector<FragmentCleanupBlendTriangleVertices>>
		triangleVertices = {};
};

/***********************************************************
* Fragment Cleanup Blend Graph Interface
************************************************************/

bool buildFragmentCleanupBlendGraph(
	FragmentCleanupBlendGraph& graph,
	const std::vector<FragmentCleanupRenderMesh>& meshes);
