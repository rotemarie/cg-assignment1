#include <stb/stb_image_write.h>

#include <ImageProcessing.h>

#include <cmath>
#include <fstream>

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

            int value = static_cast<int>(std::round(0.299 * r + 0.587 * g + 0.114 * b));
            gray[i] = Clip(value);
        }

        return gray;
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
