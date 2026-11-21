#pragma once

#include <string>

namespace ImageProcessing
{
    unsigned char Clip(int value);

    /* Converts an RGBA buffer (4 channels) to a single-channel grayscale buffer (0-255) */
    unsigned char* ToGrayscale(const unsigned char* rgba, int width, int height);

    void SavePNG(const std::string& path, const unsigned char* data, int width, int height, int channels);

    /* Writes comma-separated pixel values, rescaled from 0-255 down to 0-maxValue */
    void SaveDebugTxt(const std::string& path, const unsigned char* data, int width, int height, int maxValue);
}
