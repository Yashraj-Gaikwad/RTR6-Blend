# For more information about using CMake with Android Studio, read the
# documentation: https://d.android.com/studio/projects/add-native-code.html.
# For more examples on how to use CMake, see https://github.com/android/ndk-samples.

# Sets the minimum CMake version required for this project.
cmake_minimum_required(VERSION 3.22.1)

# Declares the project name
project("native-lib")

# Creates and names a library for OpenGL ES Triangle Demo
add_library(${CMAKE_PROJECT_NAME} SHARED
        # C++ source files
        GLESNativeLib.cpp
        vmath.h)

# Include OpenCL headers
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR})

# Compiler flags for weak symbols and visibility
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fvisibility=hidden -fvisibility-inlines-hidden")

# CRITICAL: Remove ALL strict undefined symbol checks
# OpenCL symbols will be resolved at runtime via dlopen/dlsym
string(REPLACE "-Wl,--no-undefined " "" CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS}")
string(REPLACE "-Wl,--no-undefined-version " "" CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS}")
string(REPLACE "-Wl,--fatal-warnings " "" CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS}")

# Specifies libraries CMake should link to your target library
target_link_libraries(${CMAKE_PROJECT_NAME}
        # Android libraries
        android
        log
        # OpenGL ES 3.2
        GLESv3
        EGL
        # Dynamic linker for loading OpenCL at runtime
        dl)

# Allow undefined symbols for OpenCL (will be loaded at runtime via dlopen/dlsym)
# NOTE: Do NOT use -Wl,-z,defs as it contradicts --allow-shlib-undefined
target_link_options(${CMAKE_PROJECT_NAME} PRIVATE 
        -Wl,--allow-shlib-undefined)