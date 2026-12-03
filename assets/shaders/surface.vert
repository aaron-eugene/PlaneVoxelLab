
///////////////////////////////////////////////////////////////////////////////
// assets/shaders/surface.vert
// ===========================
//
// Transforms surface geometry and passes geometric/continuous normals,
// vertex colors, tile-local UVs, and material weights to the fragment shader.
//
///////////////////////////////////////////////////////////////////////////////

#version 450 core

/***********************************************************
* Vertex Attributes
************************************************************/

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inFlatNormal;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec2 inTileUv;
layout(location = 4) in vec3 inSmoothNormal;
layout(location = 5) in vec4 inMaterialWeights;

/***********************************************************
* Uniforms
************************************************************/

uniform mat4 uModel;
uniform mat4 uViewProjection;

/***********************************************************
* Vertex Outputs
************************************************************/

flat out vec3 flatNormal;
out vec3 smoothNormal;
out vec3 vertexColor;
out vec2 tileUv;
out vec4 materialWeights;
out vec3 coveragePosition;

/***********************************************************
* Vertex Shader
************************************************************/

void main()
{
    mat3 normalMatrix = mat3(uModel);

    flatNormal = normalize(
        normalMatrix * inFlatNormal);

    smoothNormal = normalize(
        normalMatrix * inSmoothNormal);

    vertexColor = inColor;
    tileUv = inTileUv;
    materialWeights = inMaterialWeights;

    vec4 transformedPosition =
        uModel * vec4(inPosition, 1.0);

    coveragePosition = transformedPosition.xyz;

    gl_Position =
        uViewProjection * transformedPosition;
}
