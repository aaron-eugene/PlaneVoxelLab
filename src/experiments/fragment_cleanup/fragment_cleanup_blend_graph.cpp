///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_blend_graph.cpp
// ============================================================
//
// Builds compact surface-vertex connectivity from fragment cleanup topology.
//
///////////////////////////////////////////////////////////////////////////////

#include "experiments/fragment_cleanup/fragment_cleanup_blend_graph.h"

#include "experiments/fragment_cleanup/fragment_cleanup_builder.h"
#include "experiments/fragment_cleanup/fragment_cleanup_experiment.h"
#include "experiments/fragment_cleanup/fragment_cleanup_world_keys.h"

#include <glm/geometric.hpp>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <tuple>
#include <utility>
#include <vector>

// TEST
#include <chrono>

/***********************************************************
* Local Types
************************************************************/

namespace
{
	struct BlendVertexOccurrence
	{
		WorldIntersectionKey key = {};

		uint32_t meshIndex = 0;
		uint32_t triangleIndex = 0;
		uint32_t cornerIndex = 0;
	};

	struct BlendUndirectedEdge
	{
		uint32_t vertexA = UINT32_MAX;
		uint32_t vertexB = UINT32_MAX;

		float lengthMeters = 0.0f;
	};
}

/***********************************************************
* Comparison Helpers
************************************************************/

static bool isBlendVertexOccurrenceLess(
	const BlendVertexOccurrence& a,
	const BlendVertexOccurrence& b)
{
	return isWorldIntersectionKeyLess(
		a.key,
		b.key);
}

static bool isBlendVertexOccurrenceEqual(
	const BlendVertexOccurrence& a,
	const BlendVertexOccurrence& b)
{
	return
		!isWorldIntersectionKeyLess(a.key, b.key) &&
		!isWorldIntersectionKeyLess(b.key, a.key);
}

static bool isBlendUndirectedEdgeLess(
	const BlendUndirectedEdge& a,
	const BlendUndirectedEdge& b)
{
	return
		std::tie(a.vertexA, a.vertexB) <
		std::tie(b.vertexA, b.vertexB);
}

static bool isBlendUndirectedEdgeEqual(
	const BlendUndirectedEdge& a,
	const BlendUndirectedEdge& b)
{
	return
		a.vertexA == b.vertexA &&
		a.vertexB == b.vertexB;
}

/***********************************************************
* Vertex Index Building
************************************************************/

static bool buildBlendGraphVertexIndices(
	FragmentCleanupBlendGraph& graph,
	const std::vector<FragmentCleanupRenderMesh>& meshes)
{
// TEST
#ifndef NDEBUG
	using Clock = std::chrono::steady_clock;

	const auto startTime = Clock::now();
#endif
	
	std::vector<BlendVertexOccurrence> occurrences = {};

	graph.triangleVertices.resize(
		meshes.size());

	for (uint32_t meshIndex = 0;
		meshIndex < meshes.size();
		++meshIndex)
	{
		const FragmentCleanupRenderMesh& renderMesh =
			meshes[meshIndex];

		const FragmentCleanupMesh& mesh =
			renderMesh.cpuMesh;

		graph.triangleVertices[meshIndex].resize(
			mesh.topologyTriangles.size());

		for (uint32_t triangleIndex = 0;
			triangleIndex < mesh.topologyTriangles.size();
			++triangleIndex)
		{
			const FragmentCleanupTopologyTriangle& triangle =
				mesh.topologyTriangles[triangleIndex];

			for (uint32_t cornerIndex = 0;
				cornerIndex < 3;
				++cornerIndex)
			{
				BlendVertexOccurrence occurrence = {};

				occurrence.key =
					makeWorldIntersectionKey(
						renderMesh.coord,
						triangle.keys.vertices[cornerIndex]);

				occurrence.meshIndex = meshIndex;
				occurrence.triangleIndex = triangleIndex;
				occurrence.cornerIndex = cornerIndex;

				occurrences.push_back(
					occurrence);
			}
		}
	}

	//--------------------------------------------------
	// Assign One Index Per Unique World Intersection
	//--------------------------------------------------

	// TEST
#ifndef NDEBUG
	const auto collectionEndTime = Clock::now();
#endif
	
	std::sort(
		occurrences.begin(),
		occurrences.end(),
		isBlendVertexOccurrenceLess);

	// TEST
#ifndef NDEBUG
	const auto sortingEndTime = Clock::now();
#endif

	uint32_t vertexIndex = UINT32_MAX;

	for (size_t index = 0;
		index < occurrences.size();
		++index)
	{
		if (index == 0 ||
			!isBlendVertexOccurrenceEqual(
				occurrences[index - 1],
				occurrences[index]))
		{
			if (graph.vertices.size() >= UINT32_MAX)
			{
				return false;
			}

			vertexIndex =
				static_cast<uint32_t>(
					graph.vertices.size());

			graph.vertices.push_back({});
		}

		const BlendVertexOccurrence& occurrence =
			occurrences[index];

		graph.triangleVertices
			[occurrence.meshIndex]
			[occurrence.triangleIndex]
			.indices[occurrence.cornerIndex] = vertexIndex;
	}

	// TEST
#ifndef NDEBUG
	const auto mappingEndTime = Clock::now();

	std::printf(
		"Blend graph vertex indexing:\n"
		"  Occurrences: %zu\n"
		"  Collection: %.2f ms\n"
		"  Sorting: %.2f ms\n"
		"  Index assignment: %.2f ms\n",
		occurrences.size(),
		std::chrono::duration<double, std::milli>(
			collectionEndTime - startTime).count(),
		std::chrono::duration<double, std::milli>(
			sortingEndTime - collectionEndTime).count(),
		std::chrono::duration<double, std::milli>(
			mappingEndTime - sortingEndTime).count());
#endif

	return true;
}

/***********************************************************
* Undirected Edge Building
************************************************************/

static void collectBlendGraphEdges(
	std::vector<BlendUndirectedEdge>& edges,
	const FragmentCleanupBlendGraph& graph,
	const std::vector<FragmentCleanupRenderMesh>& meshes)
{
	// TEST
#ifndef NDEBUG
	using Clock = std::chrono::steady_clock;

	const auto startTime = Clock::now();
#endif
	
	for (uint32_t meshIndex = 0;
		meshIndex < meshes.size();
		++meshIndex)
	{
		const FragmentCleanupMesh& mesh =
			meshes[meshIndex].cpuMesh;

		for (uint32_t triangleIndex = 0;
			triangleIndex < mesh.topologyTriangles.size();
			++triangleIndex)
		{
			const FragmentCleanupTopologyTriangle& triangle =
				mesh.topologyTriangles[triangleIndex];

			const FragmentCleanupBlendTriangleVertices& vertices =
				graph.triangleVertices
				[meshIndex][triangleIndex];

			for (uint32_t edgeIndex = 0;
				edgeIndex < 3;
				++edgeIndex)
			{
				const uint32_t nextCorner =
					(edgeIndex + 1) % 3;

				uint32_t vertexA =
					vertices.indices[edgeIndex];

				uint32_t vertexB =
					vertices.indices[nextCorner];

				assert(vertexA < graph.vertices.size());
				assert(vertexB < graph.vertices.size());

				// Degenerate topology can produce coincident keys.
				if (vertexA == vertexB)
				{
					continue;
				}

				if (vertexB < vertexA)
				{
					std::swap(vertexA, vertexB);
				}

				BlendUndirectedEdge edge = {};

				edge.vertexA = vertexA;
				edge.vertexB = vertexB;

				edge.lengthMeters =
					glm::length(
						triangle.positions[nextCorner] -
						triangle.positions[edgeIndex]);

				assert(edge.lengthMeters >= 0.0f);

				edges.push_back(edge);
			}
		}
	}

	//--------------------------------------------------
	// Remove Duplicate Shared Edges
	//--------------------------------------------------

	// TEST
#ifndef NDEBUG
	const auto collectionEndTime = Clock::now();
#endif

	std::sort(
		edges.begin(),
		edges.end(),
		isBlendUndirectedEdgeLess);

	// TEST
#ifndef NDEBUG
	const auto sortingEndTime = Clock::now();
#endif

	edges.erase(
		std::unique(
			edges.begin(),
			edges.end(),
			isBlendUndirectedEdgeEqual),
		edges.end());

	// TEST
#ifndef NDEBUG
	const auto deduplicationEndTime = Clock::now();

	std::printf(
		"Blend graph edge construction:\n"
		"  Unique edges: %zu\n"
		"  Collection: %.2f ms\n"
		"  Sorting: %.2f ms\n"
		"  Deduplication: %.2f ms\n",
		edges.size(),
		std::chrono::duration<double, std::milli>(
			collectionEndTime - startTime).count(),
		std::chrono::duration<double, std::milli>(
			sortingEndTime - collectionEndTime).count(),
		std::chrono::duration<double, std::milli>(
			deduplicationEndTime - sortingEndTime).count());
#endif
}

/***********************************************************
* Compact Adjacency Building
************************************************************/

static bool buildBlendGraphAdjacency(
	FragmentCleanupBlendGraph& graph,
	const std::vector<BlendUndirectedEdge>& undirectedEdges)
{
	//--------------------------------------------------
	// Count Connections Per Vertex
	//--------------------------------------------------

	for (const BlendUndirectedEdge& edge : undirectedEdges)
	{
		assert(edge.vertexA < graph.vertices.size());
		assert(edge.vertexB < graph.vertices.size());

		++graph.vertices[edge.vertexA].edgeCount;
		++graph.vertices[edge.vertexB].edgeCount;
	}

	//--------------------------------------------------
	// Allocate Contiguous Connection Ranges
	//--------------------------------------------------

	size_t totalConnections = 0;

	for (FragmentCleanupBlendGraphVertex& vertex :
		graph.vertices)
	{
		if (totalConnections + vertex.edgeCount > UINT32_MAX)
		{
			return false;
		}

		vertex.firstEdge =
			static_cast<uint32_t>(
				totalConnections);

		totalConnections += vertex.edgeCount;
	}

	graph.edges.resize(totalConnections);

	std::vector<uint32_t> nextEdge(
		graph.vertices.size());

	for (uint32_t vertexIndex = 0;
		vertexIndex < graph.vertices.size();
		++vertexIndex)
	{
		nextEdge[vertexIndex] =
			graph.vertices[vertexIndex].firstEdge;
	}

	//--------------------------------------------------
	// Write Both Directions of Each Connection
	//--------------------------------------------------

	for (const BlendUndirectedEdge& edge : undirectedEdges)
	{
		graph.edges[nextEdge[edge.vertexA]++] =
		{
			edge.vertexB,
			edge.lengthMeters
		};

		graph.edges[nextEdge[edge.vertexB]++] =
		{
			edge.vertexA,
			edge.lengthMeters
		};
	}

	return true;
}

/***********************************************************
* Fragment Cleanup Blend Graph Interface
************************************************************/

bool buildFragmentCleanupBlendGraph(
	FragmentCleanupBlendGraph& graph,
	const std::vector<FragmentCleanupRenderMesh>& meshes)
{
	assert(meshes.size() <= UINT32_MAX);

	FragmentCleanupBlendGraph result = {};

#ifndef NDEBUG
	using Clock = std::chrono::steady_clock;

	const auto graphStartTime = Clock::now();
#endif

	if (!buildBlendGraphVertexIndices(
		result,
		meshes))
	{
		return false;
	}

#ifndef NDEBUG
	const auto verticesEndTime = Clock::now();
#endif

	std::vector<BlendUndirectedEdge> undirectedEdges = {};

	collectBlendGraphEdges(
		undirectedEdges,
		result,
		meshes);

#ifndef NDEBUG
	const auto edgesEndTime = Clock::now();
#endif

	if (!buildBlendGraphAdjacency(
		result,
		undirectedEdges))
	{
		return false;
	}

#ifndef NDEBUG
	const auto adjacencyEndTime = Clock::now();

	std::printf(
		"Fragment cleanup blend graph timings:\n"
		"  Vertex indexing: %.2f ms\n"
		"  Edge construction: %.2f ms\n"
		"  Adjacency construction: %.2f ms\n"
		"  Total: %.2f ms\n",
		std::chrono::duration<double, std::milli>(
			verticesEndTime - graphStartTime).count(),
		std::chrono::duration<double, std::milli>(
			edgesEndTime - verticesEndTime).count(),
		std::chrono::duration<double, std::milli>(
			adjacencyEndTime - edgesEndTime).count(),
		std::chrono::duration<double, std::milli>(
			adjacencyEndTime - graphStartTime).count());
#endif

	

#ifndef NDEBUG
	std::printf(
		"Fragment cleanup blend vertex graph:\n"
		"  Unique vertices: %zu\n"
		"  Undirected edges: %zu\n"
		"  Directed connections: %zu\n",
		result.vertices.size(),
		undirectedEdges.size(),
		result.edges.size());
#endif

	graph = std::move(result);

	return true;
}
