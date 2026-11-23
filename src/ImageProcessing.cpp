#include <stb/stb_image_write.h>

#include <ImageProcessing.h>

#include <cmath>
#include <fstream>
#include <vector>

namespace ImageProcessing
{
    unsigned char Clip(int value)
    {
        if (value < 0) return 0;
        if (value > 255) return 255;
        return static_cast<unsigned char>(value);
    }

    unsigned char* ToGrayscale(const unsigned char* rgba, int width, int height)
    {
        unsigned char* gray = new unsigned char[width * height];

        for (int i = 0; i < width * height; i++)
        {
            unsigned char r = rgba[i * 4 + 0];
            unsigned char g = rgba[i * 4 + 1];
            unsigned char b = rgba[i * 4 + 2];

            int value = (r + g + b) / 3;
            gray[i] = Clip(value);
        }

        return gray;
    }

    /* Reads a pixel, clamping out-of-bounds coordinates to the nearest edge pixel */
    static unsigned char SampleClamped(const unsigned char* data, int width, int height, int x, int y)
    {
        if (x < 0) x = 0;
        if (x >= width) x = width - 1;
        if (y < 0) y = 0;
        if (y >= height) y = height - 1;
        return data[y * width + x];
    }

    unsigned char* GaussianBlur(const unsigned char* gray, int width, int height)
    {
        static const int kernel[5][5] = {
            {1,  4,  7,  4, 1},
            {4, 16, 26, 16, 4},
            {7, 26, 41, 26, 7},
            {4, 16, 26, 16, 4},
            {1,  4,  7,  4, 1}
        };
        const int kernelSum = 273;

        unsigned char* blurred = new unsigned char[width * height];

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int sum = 0;
                for (int ky = -2; ky <= 2; ky++)
                {
                    for (int kx = -2; kx <= 2; kx++)
                    {
                        unsigned char pixel = SampleClamped(gray, width, height, x + kx, y + ky);
                        sum += pixel * kernel[ky + 2][kx + 2];
                    }
                }
                blurred[y * width + x] = Clip(sum / kernelSum);
            }
        }

        return blurred;
    }

    void ComputeGradients(const unsigned char* gray, int width, int height, float*& outMagnitude, float*& outDirection)
    {
        static const int sobelX[3][3] = {
            {-1, 0, 1},
            {-2, 0, 2},
            {-1, 0, 1}
        };
        static const int sobelY[3][3] = {
            {-1, -2, -1},
            { 0,  0,  0},
            { 1,  2,  1}
        };

        outMagnitude = new float[width * height];
        outDirection = new float[width * height];

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int gx = 0, gy = 0;
                for (int ky = -1; ky <= 1; ky++)
                {
                    for (int kx = -1; kx <= 1; kx++)
                    {
                        unsigned char pixel = SampleClamped(gray, width, height, x + kx, y + ky);
                        gx += pixel * sobelX[ky + 1][kx + 1];
                        gy += pixel * sobelY[ky + 1][kx + 1];
                    }
                }

                int index = y * width + x;
                outMagnitude[index] = std::sqrt(static_cast<float>(gx * gx + gy * gy));
                outDirection[index] = std::atan2(static_cast<float>(gy), static_cast<float>(gx));
            }
        }
    }

    unsigned char* NormalizeToByte(const float* data, int width, int height)
    {
        float minVal = data[0], maxVal = data[0];
        for (int i = 0; i < width * height; i++)
        {
            if (data[i] < minVal) minVal = data[i];
            if (data[i] > maxVal) maxVal = data[i];
        }

        unsigned char* result = new unsigned char[width * height];
        float range = (maxVal - minVal > 0.0001f) ? (maxVal - minVal) : 1.0f;

        for (int i = 0; i < width * height; i++)
        {
            int value = static_cast<int>(std::round((data[i] - minVal) / range * 255.0f));
            result[i] = Clip(value);
        }

        return result;
    }

    static float SampleClampedF(const float* data, int width, int height, int x, int y)
    {
        if (x < 0) x = 0;
        if (x >= width) x = width - 1;
        if (y < 0) y = 0;
        if (y >= height) y = height - 1;
        return data[y * width + x];
    }

    float* NonMaxSuppression(const float* magnitude, const float* direction, int width, int height)
    {
        float* suppressed = new float[width * height];

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int index = y * width + x;

                /* Normalize angle to [0, 180) so opposite directions map to the same bin */
                float degrees = direction[index] * 180.0f / static_cast<float>(M_PI);
                degrees = std::fmod(degrees + 180.0f, 180.0f);

                int dx1, dy1, dx2, dy2;
                if (degrees < 22.5f || degrees >= 157.5f)
                {
                    // Horizontal edge -> gradient points left/right
                    dx1 = -1; dy1 = 0; dx2 = 1; dy2 = 0;
                }
                else if (degrees < 67.5f)
                {
                    // Diagonal (/)
                    dx1 = 1; dy1 = -1; dx2 = -1; dy2 = 1;
                }
                else if (degrees < 112.5f)
                {
                    // Vertical edge -> gradient points up/down
                    dx1 = 0; dy1 = -1; dx2 = 0; dy2 = 1;
                }
                else
                {
                    // Diagonal (\)
                    dx1 = -1; dy1 = -1; dx2 = 1; dy2 = 1;
                }

                float current = magnitude[index];
                float neighbor1 = SampleClampedF(magnitude, width, height, x + dx1, y + dy1);
                float neighbor2 = SampleClampedF(magnitude, width, height, x + dx2, y + dy2);

                suppressed[index] = (current >= neighbor1 && current >= neighbor2) ? current : 0.0f;
            }
        }

        return suppressed;
    }

    unsigned char* CannyEdgeDetection(const unsigned char* gray, int width, int height, float highRatio, float lowRatioOfHigh)
    {
        unsigned char* blurred = GaussianBlur(gray, width, height);

        float* magnitude;
        float* direction;
        ComputeGradients(blurred, width, height, magnitude, direction);
        delete[] blurred;

        float* suppressed = NonMaxSuppression(magnitude, direction, width, height);
        delete[] magnitude;
        delete[] direction;

        float maxMagnitude = 0.0f;
        for (int i = 0; i < width * height; i++)
        {
            if (suppressed[i] > maxMagnitude) maxMagnitude = suppressed[i];
        }

        float highThreshold = highRatio * maxMagnitude;
        float lowThreshold = lowRatioOfHigh * highThreshold;

        const unsigned char STRONG = 255;
        const unsigned char WEAK = 100;
        const unsigned char NONE = 0;

        unsigned char* classified = new unsigned char[width * height];
        for (int i = 0; i < width * height; i++)
        {
            if (suppressed[i] >= highThreshold) classified[i] = STRONG;
            else if (suppressed[i] >= lowThreshold) classified[i] = WEAK;
            else classified[i] = NONE;
        }
        delete[] suppressed;

        /* Hysteresis: flood-fill from strong edges, promoting any connected weak edge to strong */
        std::vector<int> stack;
        for (int i = 0; i < width * height; i++)
        {
            if (classified[i] == STRONG) stack.push_back(i);
        }

        while (!stack.empty())
        {
            int index = stack.back();
            stack.pop_back();
            int x = index % width;
            int y = index / width;

            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    if (dx == 0 && dy == 0) continue;
                    int nx = x + dx, ny = y + dy;
                    if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;

                    int nIndex = ny * width + nx;
                    if (classified[nIndex] == WEAK)
                    {
                        classified[nIndex] = STRONG;
                        stack.push_back(nIndex);
                    }
                }
            }
        }

        /* Any weak edge not reached by hysteresis was never connected to a strong edge - discard it */
        for (int i = 0; i < width * height; i++)
        {
            if (classified[i] == WEAK) classified[i] = NONE;
        }

        return classified;
    }

    unsigned char* Halftone(const unsigned char* gray, int width, int height, int& outWidth, int& outHeight)
    {
        static const int bayer[2][2] = {
            {0, 2},
            {3, 1}
        };

        outWidth = width * 2;
        outHeight = height * 2;

        unsigned char* output = new unsigned char[outWidth * outHeight];

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                unsigned char value = gray[y * width + x];

                /* Writes both output rows (2y and 2y+1) for this input pixel together */
                for (int by = 0; by < 2; by++)
                {
                    for (int bx = 0; bx < 2; bx++)
                    {
                        float threshold = (bayer[by][bx] + 0.5f) / 4.0f * 255.0f;
                        unsigned char outPixel = (value > threshold) ? 255 : 0;

                        int outX = x * 2 + bx;
                        int outY = y * 2 + by;
                        output[outY * outWidth + outX] = outPixel;
                    }
                }
            }
        }

        return output;
    }

    unsigned char* FloydSteinberg(const unsigned char* gray, int width, int height)
    {
        float* working = new float[width * height];
        for (int i = 0; i < width * height; i++)
        {
            working[i] = static_cast<float>(gray[i]);
        }

        unsigned char* output = new unsigned char[width * height];

        const int levels = 16;
        const float step = 255.0f / (levels - 1);

        struct Target { int dx, dy; float weight; };
        static const Target targets[4] = {
            { 1, 0, 7.0f / 16.0f},
            {-1, 1, 3.0f / 16.0f},
            { 0, 1, 5.0f / 16.0f},
            { 1, 1, 1.0f / 16.0f}
        };

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int index = y * width + x;
                float oldValue = working[index];

                int level = static_cast<int>(std::round(oldValue / step));
                if (level < 0) level = 0;
                if (level > levels - 1) level = levels - 1;

                float newValue = level * step;
                output[index] = Clip(static_cast<int>(std::round(newValue)));

                float error = oldValue - newValue;

                bool valid[4];
                int validCount = 0;
                for (int t = 0; t < 4; t++)
                {
                    int nx = x + targets[t].dx;
                    int ny = y + targets[t].dy;
                    valid[t] = (nx >= 0 && nx < width && ny >= 0 && ny < height);
                    if (valid[t]) validCount++;
                }

                if (validCount == 0) continue;
                bool allValid = (validCount == 4);

                for (int t = 0; t < 4; t++)
                {
                    if (!valid[t]) continue;
                    int nx = x + targets[t].dx;
                    int ny = y + targets[t].dy;
                    float share = allValid ? (error * targets[t].weight) : (error / validCount);
                    working[ny * width + nx] += share;
                }
            }
        }

        delete[] working;
        return output;
    }

    unsigned char* ToRGBA(const unsigned char* gray, int width, int height)
    {
        unsigned char* rgba = new unsigned char[width * height * 4];

        for (int i = 0; i < width * height; i++)
        {
            rgba[i * 4 + 0] = gray[i];
            rgba[i * 4 + 1] = gray[i];
            rgba[i * 4 + 2] = gray[i];
            rgba[i * 4 + 3] = 255;
        }

        return rgba;
    }

    void SavePNG(const std::string& path, const unsigned char* data, int width, int height, int channels)
    {
        stbi_write_png(path.c_str(), width, height, channels, data, width * channels);
    }

    void SaveDebugTxt(const std::string& path, const unsigned char* data, int width, int height, int maxValue)
    {
        std::ofstream file(path);

        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int scaled = (data[y * width + x] * maxValue + 127) / 255;
                file << scaled;
                if (x != width - 1) file << ",";
            }
            file << "\n";
        }
    }
}
