#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <cstdint>
#include "GLUtils.hpp"

bool m_rotate = false;
glm::vec3 m_globeRot = glm::vec3(0.0f, 0.0f, 0.0f);
float m_deltaTime = 0.0f;


glm::mat4 m_globeTransform = m_rotate ?
    glm::rotate(float(glm::radians(23.5)), glm::vec3(1, 0, 0)) *
    glm::rotate(float(glm::radians(m_deltaTime)), glm::vec3(0, 1, 0)) :
    glm::rotate(float(m_globeRot.x), glm::vec3(1, 0, 0)) *
    glm::rotate(float(m_globeRot.y), glm::vec3(0, 1, 0)) *
    glm::rotate(float(m_globeRot.z), glm::vec3(0, 0, 1));

//Shift to Analytical Grid
inline glm::vec3 SpherifyCubePoint(const glm::vec3& p) {
    glm::vec3 p2 = p * p;
    return glm::vec3(
        p.x * glm::sqrt(1.0f - p2.y * 0.5f - p2.z * 0.5f + (p2.y * p2.z) / 3.0f),
        p.y * glm::sqrt(1.0f - p2.z * 0.5f - p2.x * 0.5f + (p2.z * p2.x) / 3.0f),
        p.z * glm::sqrt(1.0f - p2.x * 0.5f - p2.y * 0.5f + (p2.x * p2.y) / 3.0f)
    );
}

inline MeshObject<Vertex> BuildSpherifiedCubesphere(uint32_t gridSize) { 
    MeshObject<Vertex> mesh;

    struct FaceBasis { glm::vec3 normal, right, up; };
    const FaceBasis faces[6] = {
        { { 1, 0, 0 },{ 0, 0,-1 },{ 0, 1, 0 } }, // +X
        { { -1, 0, 0 },{ 0, 0, 1 },{ 0, 1, 0 } }, // -X
        { { 0, 1, 0 },{ 1, 0, 0 },{ 0, 0,-1 } }, // +Y
        { { 0,-1, 0 },{ 1, 0, 0 },{ 0, 0, 1 } }, // -Y
        { { 0, 0, 1 },{ 1, 0, 0 },{ 0, 1, 0 } }, // +Z
        { { 0, 0,-1 },{ -1, 0, 0 },{ 0, 1, 0 } }, // -Z
    };

    const uint32_t vertsPerFace = (gridSize + 1) * (gridSize + 1);
    mesh.vertexArray.reserve(6 * vertsPerFace);
    mesh.indexArray.reserve(6 * gridSize * gridSize * 6);

    for (uint32_t f = 0; f < 6; ++f) {
        const uint32_t baseVertex = static_cast<uint32_t>(mesh.vertexArray.size());
        const FaceBasis face = faces[f];

        for (uint32_t y = 0; y <= gridSize; ++y) {
            float v = (static_cast<float>(y) / gridSize) * 2.0f - 1.0f;
            for (uint32_t x = 0; x <= gridSize; ++x) {
                float u = (static_cast<float>(x) / gridSize) * 2.0f - 1.0f;

                glm::vec3 cubePos = face.normal + face.right * u + face.up * v;
                glm::vec3 sphereDir = glm::normalize(SpherifyCubePoint(cubePos));
                mesh.vertexArray.push_back({ sphereDir });
            }
        }

        const uint32_t stride = gridSize + 1;
        for (uint32_t y = 0; y < gridSize; ++y) {
            for (uint32_t x = 0; x < gridSize; ++x) {
                uint32_t i0 = baseVertex + y * stride + x;
                uint32_t i1 = i0 + 1;
                uint32_t i2 = i0 + stride;
                uint32_t i3 = i2 + 1;

                mesh.indexArray.push_back(i0);
                mesh.indexArray.push_back(i1);
                mesh.indexArray.push_back(i2);

                mesh.indexArray.push_back(i1);
                mesh.indexArray.push_back(i3);
                mesh.indexArray.push_back(i2);
            }
        }
    }

    return mesh;
}

glm::vec3 latLonToWorld(float lat, float lon) {
	lat = glm::radians(lat);
	lon = glm::radians(lon);
    float clat = cos(lat);
    return glm::vec3(
        clat * cos(lon),
        sin(lat),
        clat * sin(lon)
    );
}