#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <stb/stb_image.h>

#include <Debugger.h>
#include <VertexBuffer.h>
#include <VertexBufferLayout.h>
#include <IndexBuffer.h>
#include <VertexArray.h>
#include <Shader.h>
#include <Texture.h>
#include <Camera.h>
#include <ImageProcessing.h>

#include <iostream>

/* Window size */
const unsigned int width = 800;
const unsigned int height = 800;
// const float FOVdegree = 45.0f;  // Field Of View Angle
const float near = 0.1f;
const float far = 100.0f;

/* Shape vertices coordinates with positions, colors, and corrected texCoords */
/* Colors are white so the quad shows the bound texture untinted */
float vertices[] = {
    // positions            // colors            // texCoords
    -0.5f, -0.5f,  0.5f,    1.0f, 1.0f, 1.0f,    0.0f, 0.0f,  // Bottom-left
     0.5f, -0.5f,  0.5f,    1.0f, 1.0f, 1.0f,    1.0f, 0.0f,  // Bottom-right
     0.5f,  0.5f,  0.5f,    1.0f, 1.0f, 1.0f,    1.0f, 1.0f,  // Top-right
    -0.5f,  0.5f,  0.5f,    1.0f, 1.0f, 1.0f,    0.0f, 1.0f,  // Top-left
};

/* Indices for vertices order */
unsigned int indices[] = {
    0, 1, 2, 
    2, 3, 0
};

/* Runs the Assignment 1 image processing pipeline, writing outputs to the project root.
   Returns the grayscale buffer (caller owns it - needed afterwards for live Canny re-runs). */
unsigned char* RunImageProcessing(int& outWidth, int& outHeight)
{
    stbi_set_flip_vertically_on_load(0);

    int width, height, components;
    unsigned char* rgba = stbi_load("../Lenna.png", &width, &height, &components, 4);
    if (!rgba)
    {
        std::cout << "Failed to load ../Lenna.png" << std::endl;
        return nullptr;
    }

    unsigned char* grayscale = ImageProcessing::ToGrayscale(rgba, width, height);
    ImageProcessing::SavePNG("../Grayscale.png", grayscale, width, height, 1);
    ImageProcessing::SaveDebugTxt("../Grayscale.txt", grayscale, width, height, 15);

    unsigned char* canny = ImageProcessing::CannyEdgeDetection(grayscale, width, height);
    ImageProcessing::SavePNG("../Canny.png", canny, width, height, 1);
    ImageProcessing::SaveDebugTxt("../Canny.txt", canny, width, height, 1);
    delete[] canny;

    int halftoneWidth, halftoneHeight;
    unsigned char* halftone = ImageProcessing::Halftone(grayscale, width, height, halftoneWidth, halftoneHeight);
    ImageProcessing::SavePNG("../Haftone.png", halftone, halftoneWidth, halftoneHeight, 1);
    ImageProcessing::SaveDebugTxt("../Halftone.txt", halftone, halftoneWidth, halftoneHeight, 1);
    delete[] halftone;

    unsigned char* floydSteinberg = ImageProcessing::FloydSteinberg(grayscale, width, height);
    ImageProcessing::SavePNG("../FloyedSteinberg.png", floydSteinberg, width, height, 1);
    ImageProcessing::SaveDebugTxt("../FloyedSteinberg.txt", floydSteinberg, width, height, 15);
    delete[] floydSteinberg;

    stbi_image_free(rgba);

    outWidth = width;
    outHeight = height;
    return grayscale;
}

static float Clamp(float value, float min, float max)
{
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

int main(int argc, char* argv[])
{
    int imgWidth, imgHeight;
    unsigned char* grayscaleBuffer = RunImageProcessing(imgWidth, imgHeight);

    GLFWwindow* window;

    /* Initialize the library */
    if (!glfwInit())
    {
        return -1;
    }
    
    /* Set OpenGL to Version 3.3.0 */
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    /* Create a windowed mode window and its OpenGL context */
    window = glfwCreateWindow(width, height, "OpenGL", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    /* Load GLAD so it configures OpenGL */
    gladLoadGL();

    /* Control frame rate */
    glfwSwapInterval(1);

    /* Print OpenGL version after completing initialization */
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;

    /* Set scope so that on widow close the destructors will be called automatically */
    {
        /* Blend to fix images with transperancy */
        GLCall(glEnable(GL_BLEND));
        GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));

        /* Generate VAO, VBO, EBO and bind them */
        VertexArray va;
        VertexBuffer vb(vertices, sizeof(vertices));
        IndexBuffer ib(indices, sizeof(indices));

        VertexBufferLayout layout;
        layout.Push<float>(3);  // positions
        layout.Push<float>(3);  // colors
        layout.Push<float>(2);  // texCoords
        va.AddBuffer(vb, layout);

        /* Create one texture per assignment output, displayed top-left to bottom-right as:
           Grayscale, Canny, Halftone, Floyd-Steinberg (per the assignment spec) */
        Texture texGrayscale("../Grayscale.png");
        Texture texCanny("../Canny.png");
        Texture texHalftone("../Haftone.png");
        Texture texFloydSteinberg("../FloyedSteinberg.png");

        struct Quadrant { Texture* texture; glm::vec2 offset; };
        Quadrant quadrants[4] = {
            { &texGrayscale,      glm::vec2(-0.5f,  0.5f) },  // top-left
            { &texCanny,          glm::vec2( 0.5f,  0.5f) },  // top-right
            { &texHalftone,       glm::vec2(-0.5f, -0.5f) },  // bottom-left
            { &texFloydSteinberg, glm::vec2( 0.5f, -0.5f) },  // bottom-right
        };

        /* Create shaders */
        Shader shader("res/shaders/basic.shader");
        shader.Bind();

        /* Unbind all to prevent accidentally modifying them */
        va.Unbind();
        vb.Unbind();
        ib.Unbind();
        shader.Unbind();

        /* Enables the Depth Buffer */
    	GLCall(glEnable(GL_DEPTH_TEST));

        /* Create camera */
        Camera camera(width, height);
        camera.SetOrthographic(near, far);
        camera.EnableInputs(window);

        /* "Impress me": live-adjustable Canny thresholds.
           Up/Down change the strong-edge threshold (as a ratio of the max gradient magnitude);
           Left/Right change the weak-edge threshold (as a ratio of the strong threshold).
           Re-runs Canny end-to-end on every change and pushes the result straight into the GPU texture. */
        float highRatio = 0.15f;
        float lowRatioOfHigh = 0.4f;

        auto RecomputeCanny = [&]()
        {
            unsigned char* canny = ImageProcessing::CannyEdgeDetection(grayscaleBuffer, imgWidth, imgHeight, highRatio, lowRatioOfHigh);
            unsigned char* cannyRGBA = ImageProcessing::ToRGBA(canny, imgWidth, imgHeight);
            texCanny.Update(cannyRGBA);
            delete[] cannyRGBA;
            delete[] canny;

            std::cout << "Canny thresholds -> high ratio: " << highRatio << ", low/high ratio: " << lowRatioOfHigh << std::endl;
        };

        camera.OnArrowKey = [&](int key)
        {
            switch (key)
            {
                case GLFW_KEY_UP:    highRatio = Clamp(highRatio + 0.01f, 0.01f, 0.9f); break;
                case GLFW_KEY_DOWN:  highRatio = Clamp(highRatio - 0.01f, 0.01f, 0.9f); break;
                case GLFW_KEY_RIGHT: lowRatioOfHigh = Clamp(lowRatioOfHigh + 0.02f, 0.05f, 0.95f); break;
                case GLFW_KEY_LEFT:  lowRatioOfHigh = Clamp(lowRatioOfHigh - 0.02f, 0.05f, 0.95f); break;
                default: return;
            }
            RecomputeCanny();
        };

        std::cout << "Controls: Up/Down = Canny high threshold, Left/Right = Canny low/high ratio" << std::endl;

        /* Loop until the user closes the window */
        while (!glfwWindowShouldClose(window))
        {
            /* Set white background color */
            GLCall(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));

            /* Render here */
            GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

            /* Initialize uniform color */
            glm::vec4 color = glm::vec4(1.0, 1.0f, 1.0f, 1.0f);

            glm::mat4 view = camera.GetViewMatrix();
            glm::mat4 proj = camera.GetProjectionMatrix();

            /* Draw each of the 4 assignment outputs into its own quadrant of the window */
            for (const Quadrant& quadrant : quadrants)
            {
                glm::mat4 trans = glm::translate(glm::mat4(1.0f), glm::vec3(quadrant.offset, -1.0f));
                glm::mat4 model = trans;
                glm::mat4 mvp = proj * view * model;

                quadrant.texture->Bind();

                shader.Bind();
                shader.SetUniform4f("u_Color", color);
                shader.SetUniformMat4f("u_MVP", mvp);
                shader.SetUniform1i("u_Texture", 0);
                va.Bind();
                ib.Bind();
                GLCall(glDrawElements(GL_TRIANGLES, ib.GetCount(), GL_UNSIGNED_INT, nullptr));
            }

            /* Swap front and back buffers */
            glfwSwapBuffers(window);

            /* Poll for and process events */
            glfwPollEvents();
        }
    }

    delete[] grayscaleBuffer;

    glfwTerminate();
    return 0;
}