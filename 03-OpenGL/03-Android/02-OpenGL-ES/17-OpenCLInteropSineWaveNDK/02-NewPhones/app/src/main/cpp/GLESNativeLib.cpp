// NDK C++ OpenGL-OpenCL Sine Wave Interop
// Ported from Windows OpenGL-OpenCL implementation

#include <jni.h>
#include <android/log.h>
#include <GLES3/gl32.h>
#include <EGL/egl.h>
#include <string>
#include <cstdlib>
#include <cmath>
#include <dlfcn.h>

// Include OpenCL headers but don't link - use dlsym instead
#define CL_USE_DEPRECATED_OPENCL_1_2_APIS
#include <CL/opencl.h>

// Matrix operations
#include "vmath.h"

// Logging macro
#define LOG_TAG "AMC_NDK"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

// Attribute index
#define AMC_ATTRIBUTE_POSITION 0

// Mesh size constants
#define MIN_MESH_SIZE 64
#define MAX_MESH_SIZE 1024
#define MESH_SIZE_STEP 64
#define MESH_DEPTH 4

// Gesture type constants (must match Java values)
#define GESTURE_SINGLE_TAP 1
#define GESTURE_DOUBLE_TAP 2
#define GESTURE_LONG_PRESS 3
#define GESTURE_SCROLL 4
#define GESTURE_SWIPE_RIGHT 5  // Cycle wave patterns
#define GESTURE_SWIPE_LEFT 6   // Decrease frequency
#define GESTURE_SWIPE_UP 7     // Increase amplitude
#define GESTURE_SWIPE_DOWN 8   // Decrease amplitude

// Wave pattern constants
#define WAVE_PATTERN_SINE 0
#define WAVE_PATTERN_RIPPLE 1
#define WAVE_PATTERN_SPIRAL 2
#define WAVE_PATTERN_LISSAJOUS 3
#define NUM_WAVE_PATTERNS 4

int currentWavePattern = WAVE_PATTERN_SINE;
const char* wavePatternNames[NUM_WAVE_PATTERNS] = {
    "Sine", "Ripple", "Spiral", "Lissajous"
};

// Color cycling
#define NUM_COLORS 8
int currentColorIndex = 0;
const float colors[NUM_COLORS][3] = {
    {1.0f, 0.5f, 0.0f},  // Orange (default)
    {1.0f, 0.0f, 0.0f},  // Red
    {0.0f, 1.0f, 0.0f},  // Green
    {0.0f, 0.0f, 1.0f},  // Blue
    {1.0f, 1.0f, 0.0f},  // Yellow
    {0.0f, 1.0f, 1.0f},  // Cyan
    {1.0f, 0.0f, 1.0f},  // Magenta
    {1.0f, 1.0f, 1.0f},  // White
};
const char* colorNames[NUM_COLORS] = {
    "Orange", "Red", "Green", "Blue", "Yellow", "Cyan", "Magenta", "White"
};

// Mesh size cycling
bool meshIncreasing = true;

// Buffer reinitialization flag (deferred to render thread)
bool needsBufferReinit = false;

// Global variables - OpenGL
GLuint shaderProgramObject = 0;
GLuint vao = 0;
GLuint vbo_position_cpu = 0;
GLuint vbo_position_gpu = 0;
GLuint mvpMatrixUniform = 0;
GLuint colorUniform = 0;

vmath::mat4 perspectiveProjectionMatrix;

// Sine wave variables
unsigned int gMeshWidth = 64;
unsigned int gMeshHeight = 64;
float animationTime = 0.0f;
bool bOnGPU = false;
float waveFrequency = 4.0f;
float waveAmplitude = 0.5f;

// Color variables
float waveColor[3] = {1.0f, 0.5f, 0.0f};  // Orange
float bgColor[3] = {0.0f, 0.0f, 0.0f};    // Black

// FPS tracking
float fps = 0.0f;
int frameCount = 0;
float lastFpsUpdateTime = 0.0f;
float currentTime = 0.0f;

// CPU position array
float *position = nullptr;

// OpenCL variables
cl_int oclResult;
cl_mem oclGraphicsResource = nullptr;
cl_device_id oclDeviceID;
cl_context oclContext = nullptr;
cl_command_queue oclCommandQueue = nullptr;
cl_program oclProgram = nullptr;
cl_kernel oclKernel = nullptr;
bool oclAvailable = false;

// ==================== Dynamic OpenCL Loading ====================
// Load OpenCL library at runtime to avoid linker errors
void* oclHandle = nullptr;

// OpenCL function pointers (loaded dynamically)
typedef cl_int (*clGetPlatformIDs_fn)(cl_uint, cl_platform_id*, cl_uint*);
typedef cl_int (*clGetDeviceIDs_fn)(cl_platform_id, cl_device_type, cl_uint, cl_device_id*, cl_uint*);
typedef cl_int (*clGetDeviceInfo_fn)(cl_device_id, cl_device_info, size_t, void*, size_t*);
typedef cl_context (*clCreateContext_fn)(const cl_context_properties*, cl_uint, const cl_device_id*, void (*)(const char*, const void*, size_t, void*), void*, cl_int*);
typedef cl_command_queue (*clCreateCommandQueueWithProperties_fn)(cl_context, cl_device_id, const cl_queue_properties*, cl_int*);
typedef cl_program (*clCreateProgramWithSource_fn)(cl_context, cl_uint, const char**, const size_t*, cl_int*);
typedef cl_int (*clBuildProgram_fn)(cl_program, cl_uint, const cl_device_id*, const char*, void (*)(cl_program, void*), void*);
typedef cl_int (*clGetProgramBuildInfo_fn)(cl_program, cl_device_id, cl_program_build_info, size_t, void*, size_t*);
typedef cl_kernel (*clCreateKernel_fn)(cl_program, const char*, cl_int*);
typedef cl_mem (*clCreateFromGLBuffer_fn)(cl_context, cl_mem_flags, GLuint, cl_int*);
typedef cl_int (*clSetKernelArg_fn)(cl_kernel, cl_uint, size_t, const void*);
typedef cl_int (*clEnqueueAcquireGLObjects_fn)(cl_command_queue, cl_uint, const cl_mem*, cl_uint, const cl_event*, cl_event*);
typedef cl_int (*clEnqueueNDRangeKernel_fn)(cl_command_queue, cl_kernel, cl_uint, const size_t*, const size_t*, const size_t*, cl_uint, const cl_event*, cl_event*);
typedef cl_int (*clEnqueueReleaseGLObjects_fn)(cl_command_queue, cl_uint, const cl_mem*, cl_uint, const cl_event*, cl_event*);
typedef cl_int (*clFinish_fn)(cl_command_queue);
typedef cl_int (*clReleaseMemObject_fn)(cl_mem);
typedef cl_int (*clReleaseKernel_fn)(cl_kernel);
typedef cl_int (*clReleaseProgram_fn)(cl_program);
typedef cl_int (*clReleaseCommandQueue_fn)(cl_command_queue);
typedef cl_int (*clReleaseContext_fn)(cl_context);

// Global function pointers
clGetPlatformIDs_fn p_clGetPlatformIDs = nullptr;
clGetDeviceIDs_fn p_clGetDeviceIDs = nullptr;
clGetDeviceInfo_fn p_clGetDeviceInfo = nullptr;
clCreateContext_fn p_clCreateContext = nullptr;
clCreateCommandQueueWithProperties_fn p_clCreateCommandQueueWithProperties = nullptr;
clCreateProgramWithSource_fn p_clCreateProgramWithSource = nullptr;
clBuildProgram_fn p_clBuildProgram = nullptr;
clGetProgramBuildInfo_fn p_clGetProgramBuildInfo = nullptr;
clCreateKernel_fn p_clCreateKernel = nullptr;
clCreateFromGLBuffer_fn p_clCreateFromGLBuffer = nullptr;
clSetKernelArg_fn p_clSetKernelArg = nullptr;
clEnqueueAcquireGLObjects_fn p_clEnqueueAcquireGLObjects = nullptr;
clEnqueueNDRangeKernel_fn p_clEnqueueNDRangeKernel = nullptr;
clEnqueueReleaseGLObjects_fn p_clEnqueueReleaseGLObjects = nullptr;
clFinish_fn p_clFinish = nullptr;
clReleaseMemObject_fn p_clReleaseMemObject = nullptr;
clReleaseKernel_fn p_clReleaseKernel = nullptr;
clReleaseProgram_fn p_clReleaseProgram = nullptr;
clReleaseCommandQueue_fn p_clReleaseCommandQueue = nullptr;
clReleaseContext_fn p_clReleaseContext = nullptr;

bool loadOpenCLLibrary() {
    LOGI("Attempting to load OpenCL library...");
    
    // Try ONLY absolute system paths (avoid bundled libraries)
    // Do NOT use "libOpenCL.so" as it will load bundled incompatible version
    const char* paths[] = {
        "/vendor/lib64/libOpenCL.so",      // Vendor lib64 (most common on Adreno)
        "/system/lib64/libOpenCL.so",      // System lib64
        "/vendor/lib/libOpenCL.so",        // Vendor lib (32-bit fallback)
    };
    
    int numPaths = sizeof(paths) / sizeof(paths[0]);
    for (int i = 0; i < numPaths; i++) {
        LOGI("Trying OpenCL path: %s", paths[i]);
        // Use RTLD_LAZY to avoid early symbol resolution issues
        oclHandle = dlopen(paths[i], RTLD_LAZY | RTLD_LOCAL);
        if (oclHandle) {
            LOGI("Successfully loaded OpenCL from: %s", paths[i]);
            break;
        } else {
            LOGI("Failed to load %s: %s", paths[i], dlerror());
        }
    }
    
    if (!oclHandle) {
        LOGE("Failed to load libOpenCL.so from any path: %s", dlerror());
        return false;
    }
    
    // Load all OpenCL function pointers
    p_clGetPlatformIDs = (clGetPlatformIDs_fn)dlsym(oclHandle, "clGetPlatformIDs");
    p_clGetDeviceIDs = (clGetDeviceIDs_fn)dlsym(oclHandle, "clGetDeviceIDs");
    p_clGetDeviceInfo = (clGetDeviceInfo_fn)dlsym(oclHandle, "clGetDeviceInfo");
    p_clCreateContext = (clCreateContext_fn)dlsym(oclHandle, "clCreateContext");
    p_clCreateCommandQueueWithProperties = (clCreateCommandQueueWithProperties_fn)dlsym(oclHandle, "clCreateCommandQueueWithProperties");
    p_clCreateProgramWithSource = (clCreateProgramWithSource_fn)dlsym(oclHandle, "clCreateProgramWithSource");
    p_clBuildProgram = (clBuildProgram_fn)dlsym(oclHandle, "clBuildProgram");
    p_clGetProgramBuildInfo = (clGetProgramBuildInfo_fn)dlsym(oclHandle, "clGetProgramBuildInfo");
    p_clCreateKernel = (clCreateKernel_fn)dlsym(oclHandle, "clCreateKernel");
    p_clCreateFromGLBuffer = (clCreateFromGLBuffer_fn)dlsym(oclHandle, "clCreateFromGLBuffer");
    p_clSetKernelArg = (clSetKernelArg_fn)dlsym(oclHandle, "clSetKernelArg");
    p_clEnqueueAcquireGLObjects = (clEnqueueAcquireGLObjects_fn)dlsym(oclHandle, "clEnqueueAcquireGLObjects");
    p_clEnqueueNDRangeKernel = (clEnqueueNDRangeKernel_fn)dlsym(oclHandle, "clEnqueueNDRangeKernel");
    p_clEnqueueReleaseGLObjects = (clEnqueueReleaseGLObjects_fn)dlsym(oclHandle, "clEnqueueReleaseGLObjects");
    p_clFinish = (clFinish_fn)dlsym(oclHandle, "clFinish");
    p_clReleaseMemObject = (clReleaseMemObject_fn)dlsym(oclHandle, "clReleaseMemObject");
    p_clReleaseKernel = (clReleaseKernel_fn)dlsym(oclHandle, "clReleaseKernel");
    p_clReleaseProgram = (clReleaseProgram_fn)dlsym(oclHandle, "clReleaseProgram");
    p_clReleaseCommandQueue = (clReleaseCommandQueue_fn)dlsym(oclHandle, "clReleaseCommandQueue");
    p_clReleaseContext = (clReleaseContext_fn)dlsym(oclHandle, "clReleaseContext");
    
    // Verify all function pointers were loaded
    if (!p_clGetPlatformIDs || !p_clGetDeviceIDs || !p_clCreateContext) {
        LOGE("Failed to load critical OpenCL functions");
        dlclose(oclHandle);
        oclHandle = nullptr;
        return false;
    }
    
    LOGI("OpenCL library and all function pointers loaded successfully");
    oclAvailable = true;
    return true;
}

void unloadOpenCLLibrary() {
    if (oclHandle) {
        dlclose(oclHandle);
        oclHandle = nullptr;
        oclAvailable = false;
        LOGI("OpenCL library unloaded");
    }
}

// Function declarations
bool initialize(void);
void resize(int width, int height);
void display(void);
void update(void);
void uninitialize(void);
void sineWave(unsigned int mesh_width, unsigned int mesh_height, float time);
void reinitializeBuffers(void);

// ==================== Shader Helper Functions ====================

GLuint compileShader(GLenum shaderType, const char* shaderSource) {
    GLuint shader = glCreateShader(shaderType);
    glShaderSource(shader, 1, &shaderSource, nullptr);
    glCompileShader(shader);
    
    // Check compilation status
    GLint status;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    
    if (status == GL_FALSE) {
        GLint infoLogLength;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if (infoLogLength > 0) {
            char* infoLog = new char[infoLogLength];
            glGetShaderInfoLog(shader, infoLogLength, nullptr, infoLog);
            LOGE("Shader Compilation Error: %s", infoLog);
            delete[] infoLog;
        }
        
        glDeleteShader(shader);
        return 0;
    }
    
    return shader;
}

// ==================== JNI Functions ====================

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeInit(JNIEnv* env, jobject /* this */) {
    LOGI("========== nativeInit() called ==========");
    try {
        LOGI("Step 1: Loading OpenCL library...");
        if (!loadOpenCLLibrary()) {
            LOGE("OpenCL library not available - will use CPU mode only");
        }
        
        LOGI("Step 2: Starting OpenGL-OpenCL initialization...");
        if (!initialize()) {
            LOGE("Initialization failed!");
        } else {
            LOGI("Initialization successful!");
        }
    } catch (const std::exception& e) {
        LOGE("Exception in nativeInit: %s", e.what());
    } catch (...) {
        LOGE("Unknown exception in nativeInit");
    }
    LOGI("========== nativeInit() finished ==========");
}

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeResize(JNIEnv* env, jobject /* this */, jint width, jint height) {
    resize(width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeRender(JNIEnv* env, jobject /* this */) {
    try {
        display();
        update();
    } catch (const std::exception& e) {
        LOGE("Exception in nativeRender: %s", e.what());
    } catch (...) {
        LOGE("Unknown exception in nativeRender");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeCleanup(JNIEnv* env, jobject /* this */) {
    LOGI("========== nativeCleanup() called ==========");
    uninitialize();
    unloadOpenCLLibrary();
    LOGI("========== nativeCleanup() finished ==========");
}

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeToggleMode(JNIEnv* env, jobject /* this */) {
    if (!oclAvailable) {
        LOGI("OpenCL not available - CPU mode is the only option");
        bOnGPU = false;
    } else {
        bOnGPU = !bOnGPU;
        LOGI("Mode switched to: %s", bOnGPU ? "GPU (OpenCL)" : "CPU");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeIncreaseMeshSize(JNIEnv* env, jobject /* this */) {
    if (gMeshWidth < MAX_MESH_SIZE && gMeshHeight < MAX_MESH_SIZE) {
        gMeshWidth += MESH_SIZE_STEP;
        gMeshHeight += MESH_SIZE_STEP;
        if (gMeshWidth > MAX_MESH_SIZE) gMeshWidth = MAX_MESH_SIZE;
        if (gMeshHeight > MAX_MESH_SIZE) gMeshHeight = MAX_MESH_SIZE;
        LOGI("Mesh size increased to: %u x %u", gMeshWidth, gMeshHeight);
        reinitializeBuffers();
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeDecreaseMeshSize(JNIEnv* env, jobject /* this */) {
    if (gMeshWidth > MIN_MESH_SIZE && gMeshHeight > MIN_MESH_SIZE) {
        gMeshWidth -= MESH_SIZE_STEP;
        gMeshHeight -= MESH_SIZE_STEP;
        if (gMeshWidth < MIN_MESH_SIZE) gMeshWidth = MIN_MESH_SIZE;
        if (gMeshHeight < MIN_MESH_SIZE) gMeshHeight = MIN_MESH_SIZE;
        LOGI("Mesh size decreased to: %u x %u", gMeshWidth, gMeshHeight);
        reinitializeBuffers();
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeSetColor(JNIEnv* env, jobject /* this */, jfloat r, jfloat g, jfloat b) {
    waveColor[0] = r;
    waveColor[1] = g;
    waveColor[2] = b;
    LOGI("Wave color set to: (%.2f, %.2f, %.2f)", r, g, b);
}

// ==================== OpenGL ES Implementation ====================

bool initialize(void) {
    // Print OpenGL ES info
    LOGI("OpenGL Vendor: %s", glGetString(GL_VENDOR));
    LOGI("OpenGL Renderer: %s", glGetString(GL_RENDERER));
    LOGI("OpenGL Version: %s", glGetString(GL_VERSION));
    LOGI("GLSL Version: %s", glGetString(GL_SHADING_LANGUAGE_VERSION));
    
    // ========== OpenCL Initialization ==========
    // Only attempt OpenCL initialization if library was successfully loaded
    if (oclAvailable) {
        LOGI("Starting OpenCL platform/device detection...");
        
        // Verify function pointer is valid
        if (!p_clGetPlatformIDs) {
            LOGE("p_clGetPlatformIDs is NULL!");
            oclAvailable = false;
        } else {
            cl_platform_id oclPlatformID;
            cl_device_id* oclDeviceIDs = nullptr;
            cl_uint devCount;
            
            // Get Platform ID
            LOGI("Calling clGetPlatformIDs...");
            oclResult = p_clGetPlatformIDs(1, &oclPlatformID, nullptr);
            LOGI("clGetPlatformIDs returned: %d", oclResult);
            if(oclResult != CL_SUCCESS) {
                LOGE("clGetPlatformIDs() failed: %d", oclResult);
                oclAvailable = false;
            }
            else {
                // Get OpenCL Device Count
                oclResult = p_clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_GPU, 0, nullptr, &devCount);
                if(oclResult != CL_SUCCESS || devCount == 0) {
                    LOGE("clGetDeviceIDs() failed or no GPU devices: %d", oclResult);
                    oclAvailable = false;
                }
                else {
                    LOGI("Found %u OpenCL GPU device(s)", devCount);
                
                // Allocate memory for device IDs
                oclDeviceIDs = new cl_device_id[devCount];
                
                // Get Device IDs
                oclResult = p_clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_GPU, devCount, oclDeviceIDs, nullptr);
                if(oclResult != CL_SUCCESS) {
                    LOGE("Second clGetDeviceIDs() failed: %d", oclResult);
                    delete[] oclDeviceIDs;
                    oclAvailable = false;
                }
                else {
                    // Select first device (Adreno 630)
                    oclDeviceID = oclDeviceIDs[0];
                    delete[] oclDeviceIDs;
                    
                    // Get device name
                    char deviceName[256];
                    p_clGetDeviceInfo(oclDeviceID, CL_DEVICE_NAME, sizeof(deviceName), deviceName, nullptr);
                    LOGI("Using OpenCL Device: %s", deviceName);
                    
                    // Get EGL context for OpenCL-OpenGL interop
                    EGLDisplay eglDisplay = eglGetCurrentDisplay();
                    EGLContext eglContext = eglGetCurrentContext();
                    
                    if(eglDisplay == EGL_NO_DISPLAY || eglContext == EGL_NO_CONTEXT) {
                        LOGE("Failed to get EGL context for OpenCL interop");
                        oclAvailable = false;
                    }
                    else {
                        // Create OpenCL context with OpenGL interop
                        cl_context_properties oclContextProperties[] = {
                            CL_GL_CONTEXT_KHR, (cl_context_properties)eglContext,
                            CL_EGL_DISPLAY_KHR, (cl_context_properties)eglDisplay,
                            CL_CONTEXT_PLATFORM, (cl_context_properties)oclPlatformID,
                            0
                        };
                        
                        oclContext = p_clCreateContext(oclContextProperties, 1, &oclDeviceID, nullptr, nullptr, &oclResult);
                        if(oclResult != CL_SUCCESS) {
                            LOGE("clCreateContext() failed: %d", oclResult);
                            oclAvailable = false;
                        }
                        else {
                            LOGI("OpenCL context created with OpenGL interop");
                            
                            // Create Command Queue
                            oclCommandQueue = p_clCreateCommandQueueWithProperties(oclContext, oclDeviceID, 0, &oclResult);
                            if(oclResult != CL_SUCCESS) {
                                LOGE("clCreateCommandQueueWithProperties() failed: %d", oclResult);
                                oclAvailable = false;
                            }
                            else {
                                LOGI("OpenCL command queue created");
                                
                                // OpenCL Kernel Source Code with multiple wave patterns
                                const char* oclKernelSourceCode = 
                                    "__kernel void sineWaveKernel(__global float4 *pos, unsigned int width, unsigned int height, float time, int pattern, float freq, float amp)\n"
                                    "{\n"
                                    "    unsigned int i = get_global_id(0);\n"
                                    "    unsigned int j = get_global_id(1);\n"
                                    "    \n"
                                    "    float u = (float)i / (float)width;\n"
                                    "    float v = (float)j / (float)height;\n"
                                    "    \n"
                                    "    u = u * 2.0f - 1.0f;\n"
                                    "    v = v * 2.0f - 1.0f;\n"
                                    "    \n"
                                    "    float w = 0.0f;\n"
                                    "    \n"
                                    "    // Calculate wave based on pattern\n"
                                    "    if (pattern == 0) {\n"
                                    "        // Sine wave\n"
                                    "        w = sin(u * freq + time) * cos(v * freq + time) * amp;\n"
                                    "    } else if (pattern == 1) {\n"
                                    "        // Ripple effect (circular waves from center)\n"
                                    "        float dist = sqrt(u * u + v * v);\n"
                                    "        w = sin(dist * freq - time) * amp;\n"
                                    "    } else if (pattern == 2) {\n"
                                    "        // Spiral pattern\n"
                                    "        float angle = atan2(v, u);\n"
                                    "        float dist = sqrt(u * u + v * v);\n"
                                    "        w = sin(angle * 3.0f + dist * freq - time) * amp;\n"
                                    "    } else if (pattern == 3) {\n"
                                    "        // Lissajous curves\n"
                                    "        w = sin(u * freq + time) * cos(v * freq * 1.5f + time) * amp;\n"
                                    "    }\n"
                                    "    \n"
                                    "    pos[j * width + i] = (float4)(u, w, v, 1.0f);\n"
                                    "}\n";
                                
                                // Create OpenCL Program
                                oclProgram = p_clCreateProgramWithSource(oclContext, 1, &oclKernelSourceCode, nullptr, &oclResult);
                                if(oclResult != CL_SUCCESS) {
                                    LOGE("clCreateProgramWithSource() failed: %d", oclResult);
                                    oclAvailable = false;
                                }
                                else {
                                    // Build OpenCL Program
                                    oclResult = p_clBuildProgram(oclProgram, 1, &oclDeviceID, nullptr, nullptr, nullptr);
                                    if(oclResult != CL_SUCCESS) {
                                        size_t logSize = 0;
                                        p_clGetProgramBuildInfo(oclProgram, oclDeviceID, CL_PROGRAM_BUILD_LOG, 0, nullptr, &logSize);
                                        char* buildLog = new char[logSize];
                                        p_clGetProgramBuildInfo(oclProgram, oclDeviceID, CL_PROGRAM_BUILD_LOG, logSize, buildLog, nullptr);
                                        LOGE("clBuildProgram() failed: %d\nBuild Log: %s", oclResult, buildLog);
                                        delete[] buildLog;
                                        oclAvailable = false;
                                    }
                                    else {
                                        LOGI("OpenCL program built successfully");
                                        
                                        // Create OpenCL Kernel
                                        oclKernel = p_clCreateKernel(oclProgram, "sineWaveKernel", &oclResult);
                                        if(oclResult != CL_SUCCESS) {
                                            LOGE("clCreateKernel() failed: %d", oclResult);
                                            oclAvailable = false;
                                        }
                                        else {
                                            LOGI("OpenCL kernel created");
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        }  // Close the if (!p_clGetPlatformIDs) else block
    }
    else {
        LOGI("OpenCL not available - will use CPU mode for wave generation");
    }
    
    // ========== OpenGL ES Initialization ==========
    
    // Vertex Shader Source Code
    const char* vertexShaderSourceCode = 
        "#version 320 es\n"
        "in vec4 aPosition;\n"
        "uniform mat4 uMVPMatrix;\n"
        "void main(void)\n"
        "{\n"
        "    gl_Position = uMVPMatrix * aPosition;\n"
        "    gl_PointSize = 2.0;\n"
        "}\n";
    
    // Fragment Shader Source Code
    const char* fragmentShaderSourceCode = 
        "#version 320 es\n"
        "precision highp float;\n"
        "out vec4 FragColor;\n"
        "uniform vec3 uColor;\n"
        "void main(void)\n"
        "{\n"
        "    FragColor = vec4(uColor, 1.0);\n"
        "}\n";
    
    // Compile shaders
    GLuint vertexShaderObject = compileShader(GL_VERTEX_SHADER, vertexShaderSourceCode);
    if (vertexShaderObject == 0) {
        LOGE("Vertex shader compilation failed!");
        return false;
    }
    
    GLuint fragmentShaderObject = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSourceCode);
    if (fragmentShaderObject == 0) {
        LOGE("Fragment shader compilation failed!");
        glDeleteShader(vertexShaderObject);
        return false;
    }
    
    // Create shader program
    shaderProgramObject = glCreateProgram();
    
    // Attach shaders
    glAttachShader(shaderProgramObject, vertexShaderObject);
    glAttachShader(shaderProgramObject, fragmentShaderObject);
    
    // Bind attribute location
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
    
    // Link program
    glLinkProgram(shaderProgramObject);
    
    // Check link status
    GLint linkStatus;
    glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &linkStatus);
    
    if (linkStatus == GL_FALSE) {
        GLint infoLogLength;
        glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if (infoLogLength > 0) {
            char* infoLog = new char[infoLogLength];
            glGetProgramInfoLog(shaderProgramObject, infoLogLength, nullptr, infoLog);
            LOGE("Shader Program Link Error: %s", infoLog);
            delete[] infoLog;
        }
        
        glDeleteShader(vertexShaderObject);
        glDeleteShader(fragmentShaderObject);
        glDeleteProgram(shaderProgramObject);
        return false;
    }
    
    // Get uniform locations
    mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
    colorUniform = glGetUniformLocation(shaderProgramObject, "uColor");
    
    // Delete shader objects (no longer needed after linking)
    glDeleteShader(vertexShaderObject);
    glDeleteShader(fragmentShaderObject);
    
    // Allocate position array dynamically
    unsigned int totalSize = gMeshWidth * gMeshHeight * MESH_DEPTH;
    position = new float[totalSize];
    for(unsigned int i = 0; i < totalSize; i++) {
        position[i] = 0.0f;
    }
    LOGI("Allocated position array: %u x %u x %u = %u floats", gMeshWidth, gMeshHeight, MESH_DEPTH, totalSize);
    
    // Generate VAO
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    
    // Generate VBO for CPU path
    glGenBuffers(1, &vbo_position_cpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * MESH_DEPTH;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    // Generate VBO for GPU path (OpenCL)
    glGenBuffers(1, &vbo_position_gpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_gpu);
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    // Register OpenGL buffer with OpenCL (only if OpenCL is available)
    if (oclAvailable && oclContext != nullptr) {
        oclGraphicsResource = p_clCreateFromGLBuffer(oclContext, CL_MEM_READ_WRITE, vbo_position_gpu, &oclResult);
        if(oclResult != CL_SUCCESS) {
            LOGE("clCreateFromGLBuffer() failed: %d", oclResult);
            oclGraphicsResource = nullptr;
            oclAvailable = false;
        } else {
            LOGI("OpenCL-OpenGL interop buffer created");
        }
    } else {
        LOGI("OpenCL not available - skipping OpenGL-OpenCL interop buffer registration");
        oclGraphicsResource = nullptr;
    }
    
    glBindVertexArray(0);
    
    // Depth initialization
    glClearDepthf(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    // Clear color (black background)
    glClearColor(bgColor[0], bgColor[1], bgColor[2], 1.0f);
    
    // Initialize perspective matrix
    perspectiveProjectionMatrix = vmath::mat4::identity();
    
    LOGI("Initialization successful!");
    return true;
}

void resize(int width, int height) {
    if (height <= 0) {
        height = 1;
    }
    
    LOGI("Resize called: %dx%d", width, height);
    
    glViewport(0, 0, width, height);
    
    // Set perspective projection
    perspectiveProjectionMatrix = vmath::perspective(
        45.0f,                              // FOV
        (GLfloat)width / (GLfloat)height,   // Aspect ratio
        0.1f,                               // Near plane
        100.0f                              // Far plane
    );
}

void display(void) {
    // Handle deferred buffer reinitialization (must be done in render thread)
    if (needsBufferReinit) {
        LOGI("Performing deferred buffer reinitialization in render thread...");
        reinitializeBuffers();
        needsBufferReinit = false;
    }
    
    // Clear buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Use shader program
    glUseProgram(shaderProgramObject);
    
    // Create model-view matrix
    vmath::mat4 modelViewMatrix = vmath::mat4::identity();
    modelViewMatrix = vmath::translate(0.0f, 0.0f, -1.0f);
    
    // Create MVP matrix
    vmath::mat4 modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // Send MVP matrix to vertex shader
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Send color uniform
    glUniform3fv(colorUniform, 1, waveColor);
    
    // Bind VAO
    glBindVertexArray(vao);
    
    if(bOnGPU && oclKernel != nullptr && oclGraphicsResource != nullptr) {
        // GPU path: Use OpenCL kernel
        
        // Set kernel arguments
        oclResult = p_clSetKernelArg(oclKernel, 0, sizeof(cl_mem), &oclGraphicsResource);
        oclResult = p_clSetKernelArg(oclKernel, 1, sizeof(unsigned int), &gMeshWidth);
        oclResult = p_clSetKernelArg(oclKernel, 2, sizeof(unsigned int), &gMeshHeight);
        oclResult = p_clSetKernelArg(oclKernel, 3, sizeof(float), &animationTime);
        oclResult = p_clSetKernelArg(oclKernel, 4, sizeof(int), &currentWavePattern);
        oclResult = p_clSetKernelArg(oclKernel, 5, sizeof(float), &waveFrequency);
        oclResult = p_clSetKernelArg(oclKernel, 6, sizeof(float), &waveAmplitude);
        
        // Acquire OpenGL buffer for OpenCL
        oclResult = p_clEnqueueAcquireGLObjects(oclCommandQueue, 1, &oclGraphicsResource, 0, nullptr, nullptr);
        if(oclResult != CL_SUCCESS) {
            LOGE("clEnqueueAcquireGLObjects() failed: %d", oclResult);
            return;
        }
        
        // Execute OpenCL kernel
        size_t globalWorkSize[2] = {gMeshWidth, gMeshHeight};
        size_t localWorkSize[2] = {8, 8};
        
        oclResult = p_clEnqueueNDRangeKernel(oclCommandQueue, oclKernel, 2, nullptr, globalWorkSize, localWorkSize, 0, nullptr, nullptr);
        if(oclResult != CL_SUCCESS) {
            LOGE("clEnqueueNDRangeKernel() failed: %d", oclResult);
            return;
        }
        
        // Release OpenGL buffer
        oclResult = p_clEnqueueReleaseGLObjects(oclCommandQueue, 1, &oclGraphicsResource, 0, nullptr, nullptr);
        if(oclResult != CL_SUCCESS) {
            LOGE("clEnqueueReleaseGLObjects() failed: %d", oclResult);
            return;
        }
        
        // Wait for OpenCL to finish
        p_clFinish(oclCommandQueue);
        
        // Bind GPU buffer and draw
        glBindBuffer(GL_ARRAY_BUFFER, vbo_position_gpu);
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    } else {
        // CPU path: Generate sine wave and upload to GPU
        sineWave(gMeshWidth, gMeshHeight, animationTime);
        
        glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cpu);
        unsigned int meshArraySize = gMeshWidth * gMeshHeight * MESH_DEPTH;
        glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), position, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    }
    
    // Draw points
    glDrawArrays(GL_POINTS, 0, gMeshWidth * gMeshHeight);
    
    // Unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

void update(void) {
    animationTime += 0.01f;
    
    // Update FPS counter
    frameCount++;
    currentTime += 0.016f; // Approximate 60 FPS
    
    if (currentTime - lastFpsUpdateTime >= 1.0f) {
        fps = frameCount / (currentTime - lastFpsUpdateTime);
        frameCount = 0;
        lastFpsUpdateTime = currentTime;
        
        // Log stats every second
        LOGI("=== STATS === Mode: %s | Mesh: %ux%u | FPS: %.1f | Color: RGB(%.1f,%.1f,%.1f) | Freq: %.1f | Amp: %.2f",
             bOnGPU ? "GPU" : "CPU",
             gMeshWidth, gMeshHeight,
             fps,
             waveColor[0], waveColor[1], waveColor[2],
             waveFrequency, waveAmplitude);
    }
}

void sineWave(unsigned int mesh_width, unsigned int mesh_height, float time) {
    for(unsigned int i = 0; i < gMeshWidth; i++) {
        for(unsigned int j = 0; j < gMeshHeight; j++) {
            float u = (float)i / (float)mesh_width;
            float v = (float)j / (float)mesh_height;
            
            u = u * 2.0f - 1.0f;
            v = v * 2.0f - 1.0f;
            
            float w = 0.0f;
            
            // Calculate wave height based on current pattern
            switch(currentWavePattern) {
                case WAVE_PATTERN_SINE:
                    // Standard sine wave
                    w = sinf(u * waveFrequency + time) * cosf(v * waveFrequency + time) * waveAmplitude;
                    break;
                    
                case WAVE_PATTERN_RIPPLE:
                    // Ripple effect (circular waves from center)
                    {
                        float dist = sqrtf(u * u + v * v);
                        w = sinf(dist * waveFrequency - time) * waveAmplitude;
                    }
                    break;
                    
                case WAVE_PATTERN_SPIRAL:
                    // Spiral pattern
                    {
                        float angle = atan2f(v, u);
                        float dist = sqrtf(u * u + v * v);
                        w = sinf(angle * 3.0f + dist * waveFrequency - time) * waveAmplitude;
                    }
                    break;
                    
                case WAVE_PATTERN_LISSAJOUS:
                    // Lissajous curves
                    w = sinf(u * waveFrequency + time) * cosf(v * waveFrequency * 1.5f + time) * waveAmplitude;
                    break;
                    
                default:
                    w = 0.0f;
                    break;
            }
            
            // Calculate linear index
            unsigned int index = (i * gMeshHeight + j) * MESH_DEPTH;
            
            position[index + 0] = u;      // X
            position[index + 1] = w;      // Y (height)
            position[index + 2] = v;      // Z
            position[index + 3] = 1.0f;   // W
        }
    }
}

// ==================== Gesture Handling ====================
void handleGesture(int gestureType) {
    switch(gestureType) {
        case GESTURE_SINGLE_TAP:
            // Cycle through colors
            currentColorIndex = (currentColorIndex + 1) % NUM_COLORS;
            waveColor[0] = colors[currentColorIndex][0];
            waveColor[1] = colors[currentColorIndex][1];
            waveColor[2] = colors[currentColorIndex][2];
            LOGI("Color changed to: %s", colorNames[currentColorIndex]);
            break;
            
        case GESTURE_DOUBLE_TAP:
            // Cycle mesh size
            if (meshIncreasing) {
                if (gMeshWidth < MAX_MESH_SIZE && gMeshHeight < MAX_MESH_SIZE) {
                    gMeshWidth += MESH_SIZE_STEP;
                    gMeshHeight += MESH_SIZE_STEP;
                    needsBufferReinit = true;  // Defer to render thread
                    LOGI("Mesh size increased to: %u x %u (pending buffer reinit)", gMeshWidth, gMeshHeight);
                } else {
                    // Switch to decreasing
                    meshIncreasing = false;
                }
            } else {
                if (gMeshWidth > MIN_MESH_SIZE && gMeshHeight > MIN_MESH_SIZE) {
                    gMeshWidth -= MESH_SIZE_STEP;
                    gMeshHeight -= MESH_SIZE_STEP;
                    needsBufferReinit = true;  // Defer to render thread
                    LOGI("Mesh size decreased to: %u x %u (pending buffer reinit)", gMeshWidth, gMeshHeight);
                } else {
                    // Switch to increasing
                    meshIncreasing = true;
                }
            }
            break;
            
        case GESTURE_LONG_PRESS:
            // Toggle CPU/GPU mode
            bOnGPU = !bOnGPU;
            needsBufferReinit = true;  // Reinitialize buffers when switching modes
            LOGI("Mode switched to: %s (pending buffer reinit)", bOnGPU ? "GPU (OpenCL)" : "CPU");
            break;
            
        case GESTURE_SCROLL:
            // Exit app
            LOGI("Exiting application...");
            //exit(0);
            break;
            
        case GESTURE_SWIPE_RIGHT:
            // Cycle wave patterns
            currentWavePattern = (currentWavePattern + 1) % NUM_WAVE_PATTERNS;
            LOGI("Wave pattern changed to: %s", wavePatternNames[currentWavePattern]);
            break;
            
        case GESTURE_SWIPE_LEFT:
            // Decrease frequency
            waveFrequency -= 0.5f;
            if (waveFrequency < 0.5f) waveFrequency = 0.5f;
            LOGI("Frequency decreased to: %.1f", waveFrequency);
            break;
            
        case GESTURE_SWIPE_UP:
            // Increase amplitude
            waveAmplitude += 0.1f;
            if (waveAmplitude > 1.0f) waveAmplitude = 1.0f;
            LOGI("Amplitude increased to: %.2f", waveAmplitude);
            break;
            
        case GESTURE_SWIPE_DOWN:
            // Decrease amplitude
            waveAmplitude -= 0.1f;
            if (waveAmplitude < 0.1f) waveAmplitude = 0.1f;
            LOGI("Amplitude decreased to: %.2f", waveAmplitude);
            break;
            
        default:
            LOGE("Unknown gesture type: %d", gestureType);
            break;
    }
}

void reinitializeBuffers(void) {
    LOGI("reinitializeBuffers() starting... (GPU mode: %s)", bOnGPU ? "YES" : "NO");
    
    // Step 1: Release old OpenCL graphics resource if it exists
    // (we need to release it before deleting the OpenGL buffer, regardless of current mode)
    if (oclGraphicsResource != nullptr) {
        LOGI("Releasing old OpenCL graphics resource...");
        p_clReleaseMemObject(oclGraphicsResource);
        oclGraphicsResource = nullptr;
    }
    
    // Step 2: Finish all OpenCL operations before modifying OpenGL buffer
    if (oclAvailable && oclCommandQueue != nullptr) {
        LOGI("Calling clFinish() to wait for OpenCL operations...");
        p_clFinish(oclCommandQueue);
        LOGI("clFinish() completed");
    }
    
    // Step 3: Finish all OpenGL operations
    LOGI("Calling glFinish() to wait for OpenGL operations...");
    glFinish();
    LOGI("glFinish() completed");
    
    // Step 4: Delete old GPU buffer
    if (vbo_position_gpu) {
        LOGI("Deleting old VBO...");
        glDeleteBuffers(1, &vbo_position_gpu);
        vbo_position_gpu = 0;
        LOGI("Old VBO deleted");
    }
    
    // Step 5: Reallocate position array
    unsigned int totalSize = gMeshWidth * gMeshHeight * MESH_DEPTH;
    if (position != nullptr) {
        delete[] position;
        position = nullptr;
    }
    position = new float[totalSize];
    for(unsigned int i = 0; i < totalSize; i++) {
        position[i] = 0.0f;
    }
    LOGI("Reallocated position array: %u x %u x %u = %u floats", gMeshWidth, gMeshHeight, MESH_DEPTH, totalSize);
    
    // Step 6: Create new GPU buffer
    LOGI("Creating new VBO...");
    glGenBuffers(1, &vbo_position_gpu);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_gpu);
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * MESH_DEPTH;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    LOGI("New VBO created");
    
    // Step 7: Ensure OpenGL buffer is fully created before OpenCL registration
    LOGI("Calling glFinish() to ensure buffer is ready...");
    glFinish();
    LOGI("glFinish() completed, buffer ready for OpenCL");
    
    // Step 8: Re-register OpenCL graphics resource only if OpenCL is available and in GPU mode
    if (oclAvailable && bOnGPU) {
        LOGI("Attempting to register buffer with OpenCL...");
        
        // Verify VBO is valid
        if (vbo_position_gpu == 0) {
            LOGE("ERROR: VBO is invalid (0)!");
            return;
        }
        
        // Ensure OpenCL command queue is empty before creating new graphics resource
        if (oclCommandQueue != nullptr) {
            LOGI("Calling clFinish() before buffer registration...");
            p_clFinish(oclCommandQueue);
            LOGI("clFinish() completed");
        }
        
        LOGI("Creating OpenCL graphics resource from VBO %u...", vbo_position_gpu);
        oclGraphicsResource = p_clCreateFromGLBuffer(oclContext, CL_MEM_READ_WRITE, vbo_position_gpu, &oclResult);
        
        if(oclResult != CL_SUCCESS) {
            LOGE("clCreateFromGLBuffer() failed: %d (VBO: %u)", oclResult, vbo_position_gpu);
            oclGraphicsResource = nullptr;
        } else {
            LOGI("OpenCL-OpenGL interop re-initialized for new mesh size (VBO: %u)", vbo_position_gpu);
        }
    } else {
        LOGI("Using CPU mode for mesh resize (OpenCL available: %s, GPU mode: %s)", 
             oclAvailable ? "YES" : "NO", bOnGPU ? "YES" : "NO");
    }
    
    LOGI("reinitializeBuffers() completed");
}

void uninitialize(void) {
    // Free position array
    if (position != nullptr) {
        delete[] position;
        position = nullptr;
    }
    
    // Release OpenCL resources (only if OpenCL was available)
    if (oclAvailable) {
        if (oclGraphicsResource != nullptr) {
            p_clReleaseMemObject(oclGraphicsResource);
            oclGraphicsResource = nullptr;
        }
        
        if (oclKernel != nullptr) {
            p_clReleaseKernel(oclKernel);
            oclKernel = nullptr;
        }
        
        if (oclProgram != nullptr) {
            p_clReleaseProgram(oclProgram);
            oclProgram = nullptr;
        }
        
        if (oclCommandQueue != nullptr) {
            p_clReleaseCommandQueue(oclCommandQueue);
            oclCommandQueue = nullptr;
        }
        
        if (oclContext != nullptr) {
            p_clReleaseContext(oclContext);
            oclContext = nullptr;
        }
    }
    
    // Delete VBOs
    if (vbo_position_cpu) {
        glDeleteBuffers(1, &vbo_position_cpu);
        vbo_position_cpu = 0;
    }
    
    if (vbo_position_gpu) {
        glDeleteBuffers(1, &vbo_position_gpu);
        vbo_position_gpu = 0;
    }
    
    // Delete VAO
    if (vao) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
    
    // Delete shader program
    if (shaderProgramObject) {
        glUseProgram(shaderProgramObject);
        
        GLint numShaders;
        glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
        
        if (numShaders > 0) {
            GLuint* pShaders = new GLuint[numShaders];
            glGetAttachedShaders(shaderProgramObject, numShaders, nullptr, pShaders);
            
            for (int i = 0; i < numShaders; i++) {
                glDetachShader(shaderProgramObject, pShaders[i]);
                glDeleteShader(pShaders[i]);
            }
            
            delete[] pShaders;
        }
        
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject);
        shaderProgramObject = 0;
    }
    
    LOGI("Cleanup complete!");
}

// ==================== JNI Gesture Handler ====================
extern "C" JNIEXPORT void JNICALL
Java_com_amc_window_GLESView_nativeOnGesture(JNIEnv* env, jobject /* this */, jint gestureType) {
    LOGI("Gesture detected: %d", gestureType);
    handleGesture(gestureType);
}

// ==================== JNI Stats Getters ====================
extern "C" JNIEXPORT jstring JNICALL
Java_com_amc_window_GLESView_nativeGetStats(JNIEnv* env, jobject /* this */) {
    char statsBuffer[512];
    snprintf(statsBuffer, sizeof(statsBuffer),
        "Mode: %s | Mesh: %ux%u | FPS: %.1f\nColor: %s | Pattern: %s\nFreq: %.1f | Amp: %.2f",
        bOnGPU ? "GPU (OpenCL)" : "CPU",
        gMeshWidth, gMeshHeight,
        fps,
        colorNames[currentColorIndex],
        wavePatternNames[currentWavePattern],
        waveFrequency, waveAmplitude);
    
    return env->NewStringUTF(statsBuffer);
}

extern "C" JNIEXPORT jfloat JNICALL
Java_com_amc_window_GLESView_nativeGetFPS(JNIEnv* env, jobject /* this */) {
    return fps;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_amc_window_GLESView_nativeGetMode(JNIEnv* env, jobject /* this */) {
    return env->NewStringUTF(bOnGPU ? "GPU (OpenCL)" : "CPU");
}

extern "C" JNIEXPORT jint JNICALL
Java_com_amc_window_GLESView_nativeGetMeshSize(JNIEnv* env, jobject /* this */) {
    return gMeshWidth;
}
