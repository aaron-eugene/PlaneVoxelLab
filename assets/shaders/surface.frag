///////////////////////////////////////////////////////////////////////////////
// assets/shaders/surface.frag
// ===========================
//
// Renders textured surfaces with configurable geometric/continuous
// normal blending and directional lighting.
//
// Supports unlit visualization of surface normals and vertex colors.
//
///////////////////////////////////////////////////////////////////////////////

#version 450 core

/***********************************************************
* Fragment Inputs
************************************************************/

flat in vec3 flatNormal;
in vec3 smoothNormal;
in vec3 vertexColor;
in vec2 tileUv;

/***********************************************************
* Uniforms
************************************************************/

uniform sampler2D uTexture;

uniform vec3 uLightDirection;
uniform vec3 uAmbientColor;
uniform vec3 uLightColor;
uniform float uAmbientStrength;
uniform float uDiffuseStrength;

uniform float uNormalBlend;

uniform bool uVisualizeNormals;
uniform bool uVisualizeDebugColors;

/***********************************************************
* Fragment Output
************************************************************/

layout(location = 0) out vec4 outColor;

/***********************************************************
* Fragment Shader
************************************************************/

void main()
{
    vec3 normal = normalize(
        mix(
            normalize(flatNormal),
            normalize(smoothNormal),
            clamp(uNormalBlend, 0.0, 1.0)));

    if (uVisualizeNormals)
    {
        outColor = vec4(
            normal * 0.5 + 0.5,
            1.0);

        return;
    }

    if (uVisualizeDebugColors)
    {
        outColor = vec4(vertexColor, 1.0);
        return;
    }

    vec3 lightDirection =
        normalize(-uLightDirection);

    float diffuse =
        max(
            dot(normal, lightDirection),
            0.0);

vec3 ambientLighting =
    uAmbientColor *
    uAmbientStrength;

vec3 directLighting =
    uLightColor *
    uDiffuseStrength *
    diffuse;

vec3 lighting =
    clamp(
        ambientLighting + directLighting,
        vec3(0.0),
        vec3(1.0));

    vec3 texelColor =
        texture(uTexture, tileUv).rgb;

    vec3 finalColor =
        texelColor *
        vertexColor *
        lighting;

    outColor = vec4(finalColor, 1.0);
}
