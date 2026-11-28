# SDL3 + OpenGL behind a thin Renderer, built with LLVM-MinGW

The game targets Windows first and iPad later. We use SDL3 for window, input, touch and audio because it runs on iOS, and OpenGL 3.3 for drawing because it is quick to get going on Windows. Apple has deprecated OpenGL, so all drawing goes through a small `Renderer` interface that game code never bypasses; the iPad port can then swap in a Metal (or SDL_GPU) backend without touching gameplay. We build with clang (LLVM-MinGW) + CMake + Ninja rather than MSVC so the same compiler family is used on Windows and on Apple platforms.

## Considered Options

- GLFW: desktop only, no iOS.
- Raw Win32: Windows only.
- MSVC Build Tools: heavier install, needs admin, different compiler from the Apple side.
