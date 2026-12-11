#pragma once

#include <wv/rendering/Renderer.h>

namespace ScuffedMinecraft
{
	inline WillowVox::Mesh CreateCubeMesh(WillowVox::Renderer& renderer)
	{
        std::vector<Vertex> cubeVertices = {
                { { -0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f } },
                { { -0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f } },
                { { -0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f } },
                { { -0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f } },

                { {  0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f } },
                { {  0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f } },
                { {  0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f } },
                { {  0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f } },

                { { -0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f } },
                { {  0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f } },
                { { -0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f } },
                { {  0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f } },

                { { -0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f } },
                { {  0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f } },
                { { -0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f } },
                { {  0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f } },

                { {  0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f } },
                { { -0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f } },
                { {  0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f } },
                { { -0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f } },

                { { -0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f } },
                { {  0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f } },
                { { -0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f } },
                { {  0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f } },
        };

        std::vector<uint32_t> cubeIndices = {
            0, 2, 1, 1, 2, 3,
            4, 6, 5, 5, 6, 7,
            8, 10, 9, 9, 10, 11,
            12, 14, 13, 13, 14, 15,
            16, 18, 17, 17, 18, 19,
            20, 22, 21, 21, 22, 23,
        };

        return renderer.CreateMesh<Vertex>(cubeVertices, cubeIndices);
	}
}