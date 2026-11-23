# Engine Changes — Assignment 1 (Image Processing)

Short explanation of what was changed in the starter engine to complete the assignment.

## New file: `src/ImageProcessing.h` / `src/ImageProcessing.cpp`

All image-processing logic lives here, kept separate from the engine's rendering code.

- `ToGrayscale`: converts the loaded RGB image to grayscale (plain average of R, G, B).
- `GaussianBlur`, `ComputeGradients`, `NonMaxSuppression`, `CannyEdgeDetection`: the four
  stages of Canny edge detection (noise reduction, gradient calculation, non-maximum
  suppression, double thresholding + hysteresis), composed into one function.
- `Halftone`: expands each pixel into a 2x2 black/white block using ordered (Bayer)
  dithering.
- `FloydSteinberg`: reduces 256 grayscale levels to 16 using error-diffusion dithering.
- `Clip`, `SamplClamped`/`SampleClampedF`, `SavePNG`, `SaveDebugTxt`, `NormalizeToByte`,
  `ToRGBA`: small shared helpers used across the above (clamping, border-safe pixel
  reads, writing the PNG/txt outputs).

## `src/main.cpp`

- Added `RunImageProcessing()`, called at the start of `main()` before the OpenGL window
  opens. Loads `Lenna.png`, runs it through all four `ImageProcessing` functions, and
  writes the required `.png`/`.txt` outputs to the project root.
- Changed the quad's vertex colors from red/green/blue/yellow (the original demo's
  corner colors) to white, so the textures render without being tinted.
- Added 4 `Texture` objects (one per output) and draw the same quad 4 times with
  different texture bindings and position offsets, tiling them into a 2x2 grid in the
  window (Grayscale, Canny, Halftone, Floyd-Steinberg — top-left to bottom-right).
- Added the live-adjustable Canny threshold controls (see below).

## `src/Camera.h` / `src/Camera.cpp`

The engine already had arrow-key handling in `KeyCallback`, but it only printed a debug
message. Added a public hook, `OnArrowKey`, so the application can react to arrow key
presses instead of just logging them.

## `src/Texture.h` / `src/Texture.cpp`

Added an `Update` method so an existing texture's pixel data can be replaced on the fly,
instead of only being loadable once from a file at construction time.

---

## "impress me": live-adjustable Canny thresholds

Canny's final stage (double thresholding + hysteresis) relies on two threshold values
that decide how aggressively edges get kept or discarded. Instead of hardcoding fixed
numbers, these can be adjusted **live, while the program is running**, using the arrow
keys (no restart needed):

- **Up / Down**: raise/lower the strong-edge threshold
- **Left / Right**: raise/lower the weak-edge threshold

Each key press re-runs the full Canny pipeline with the new values and updates the
on-screen result immediately, so you can watch noise appear as the thresholds loosen, and
real contours start breaking apart if tightened too far. Only the Canny quadrant responds
to this. Grayscale, Halftone, and Floyd-Steinberg have no equivalent threshold to tune.

This is what `CannyEdgeDetection`'s threshold parameters, `Camera::OnArrowKey`, and
`Texture::Update` (described above) are for — `main.cpp` connects them by assigning a
function to `OnArrowKey` that adjusts the threshold values and re-runs Canny, pushing the
result into the texture via `Texture::Update`.

**To try it**: run `./main` from `bin/`, click the "OpenGL" window to give it keyboard
focus, then press Up/Down/Left/Right and watch the top-right quadrant change. The
terminal prints the current threshold values after every change.
