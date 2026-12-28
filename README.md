# Requirements
This project requires the **`CMake`** build system package versioning **`>=3.10`**, as well as the following packages/toolchains for the henceforth listed operating systems:
### 1. Linux:
  - **`GCC`** or **`Clang`** **x64** compiler toolchain/s supporting the **`C++20`** language standard; 
  - **`glslang`** _GLSL/HLSL_ to _SPIR-V_ shader compiler tool;
### 2. Windows (applies to cross-compilation on Linux as well):
  - **MinGW** **x64** compiler toolchain supporting the **`C++20`** language standard;
  - The **`glslang`** _GLSL/HLSL_ to _SPIR-V_ shader compiler tool is provided in the **`<root>/thirdparty/glslang/bin`** directory **`(glslang.exe)`**;
### 3. Shared requirements:
  - **64-bit** compatible CPU;
  - **`Vulkan 1.x`** compatible GPU;
# How to build and install

1. Clone the repository by prompting **```git clone https://github.com/DrSTAHP/mandelbrot-cpp.git --recursive <path>```** into your command line.
_Do **NOT** use GitHub's manual download!_ You need to clone this repository recursively to inherit the necessary submodules required by this project.

2. Proceed to the root path of the cloned repository prompting **```cd <path>```** and initialize all the necessary submodules recursively with **```git submodule update --init --recursive```**. This step is necessary only once after each repository initialization.

3. There are several build presets you may choose from. Each has a debug and release variant, as well as a couple of toolchains to choose from (with the exception of Windows being MinGW exclusive).
Prompt **```cmake --build --list-presets```** to retrieve a list of them. After you've chosen the desired preset, use **```cmake --preset <your-chosen-preset>```** to select it in the build system. This step is necessary only once after each individual preset initialization. 

4. Once you have selected the build preset, prompt **```cmake --build --preset <currently-selected-preset> --target install```** to build the project and install it. You will find the properly installed build under the **`<root>/build/install/<built-preset>`** directory.
