#pragma once

#include <string>

namespace ImageProcessing
{
    unsigned char Clip(int value);

    /* Converts an RGBA buffer (4 channels) to a single-channel grayscale buffer (0-255) */
    unsigned char* ToGrayscale(const unsigned char* rgba, int width, int height);

    /* Smooths a single-channel buffer with a 5x5 Gaussian kernel (sigma ~1.4), clamping at borders */
    unsigned char* GaussianBlur(const unsigned char* gray, int width, int height);

    /* Computes Sobel gradient magnitude and direction (radians, via atan2). Caller owns both output buffers. */
    void ComputeGradients(const unsigned char* gray, int width, int height, float*& outMagnitude, float*& outDirection);

    /* Normalizes a float buffer to 0-255 for visualization/saving, based on its own min/max */
    unsigned char* NormalizeToByte(const float* data, int width, int height);

    /* Thins edges: keeps a pixel's magnitude only if it's a local max along its gradient direction, else 0 */
    float* NonMaxSuppression(const float* magnitude, const float* direction, int width, int height);

    /* Produces the final binary (0/255) Canny edge map via double thresholding + hysteresis edge tracking.
       highRatio sets the strong-edge threshold as a fraction of the image's max gradient magnitude;
       lowRatioOfHigh sets the weak-edge threshold as a fraction of the (already computed) high threshold. */
    unsigned char* CannyEdgeDetection(const unsigned char* gray, int width, int height, float highRatio = 0.15f, float lowRatioOfHigh = 0.4f);

    /* Expands each pixel into a 2x2 black/white block via Bayer ordered dithering. Outputs double the resolution. */
    unsigned char* Halftone(const unsigned char* gray, int width, int height, int& outWidth, int& outHeight);

    /* Reduces 256-level grayscale to 16 levels via Floyd-Steinberg error diffusion dithering */
    unsigned char* FloydSteinberg(const unsigned char* gray, int width, int height);

    /* Expands a single-channel buffer into RGBA (replicating into R,G,B, alpha=255) for GPU upload */
    unsigned char* ToRGBA(const unsigned char* gray, int width, int height);

    void SavePNG(const std::string& path, const unsigned char* data, int width, int height, int channels);

    /* Writes comma-separated pixel values, rescaled from 0-255 down to 0-maxValue */
    void SaveDebugTxt(const std::string& path, const unsigned char* data, int width, int height, int maxValue);
}
