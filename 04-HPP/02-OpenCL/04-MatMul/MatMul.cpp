

// header files

// standard headers
#include <iostream>
#include <vector>
#include <cmath> // fabs()

// cuda headers
// OpenCL headers
#include <CL/opencl.h>

#include "helper_timer.h" // Assuming this is a custom header

// macros
#define BLOCK_WIDTH 64

// global variables
cl_platform_id oclPlatformID;
cl_device_id oclDeviceID;

cl_context oclContext;
cl_command_queue oclCommandQueue;

cl_program oclProgram;
cl_kernel oclKernel;

std::vector<int> hostA;
std::vector<int> hostB;
std::vector<int> hostC;
std::vector<int> gold;

cl_mem deviceA = NULL;
cl_mem deviceB = NULL;
cl_mem deviceC = NULL;

float timeOnCPU = 0.0f;
float timeOnGPU = 0.0f;

// OpenCL kernel
const char* oclSourceCode =
"kernel void matMulGPU(__global int *A, __global int *B, __global int *C, int "
"numARows, int numAColumns, int numBColumns, int numCColumns) {\n"
"    int row = get_global_id(0);\n"
"    int column = get_global_id(1);\n"
"    if ((row < numARows) && (column < numBColumns)) {\n"
"        int value = 0;\n"
"        for (int k = 0; k < numAColumns; k++) {\n"
"            int a = A[row * numAColumns + k];\n"
"            int b = B[k * numBColumns + column];\n"
"            value += a * b;\n"
"        }\n"
"        C[row * numCColumns + column] = value;\n"
"    }\n"
"}\n";

// HPP Seminar 2022\opencl\MatMul.cpp

int main(int argc, char* argv[]) {
  // function declarations
  auto InitA = [](std::vector<int>& data, int row, int col) {
    int num = 1;
    for (int i = 0; i < row; i++) {
      for (int j = 0; j < col; j++) {
        data[i * col + j] = num;
        num++;
      }
    }
  };

  auto InitB = [](std::vector<int>& data, int row, int col) {
    int num = BLOCK_WIDTH;
    for (int i = 0; i < row; i++) {
      for (int j = 0; j < col; j++) {
        data[i * col + j] = num;
        num--;
      }
    }
  };

  auto matMulCPU = [](std::vector<int>& A, std::vector<int>& B,
                      std::vector<int>& C, int numARows, int numAColumns,
                      int numBColumns, int numCColumns) {
    // code
    StopWatchInterface* timer = NULL;
     sdkCreateTimer(&timer);
     sdkStartTimer(&timer);

    for (int i = 0; i < numARows; ++i) {
      for (int j = 0; j < numBColumns; ++j) {
        int value = 0;
        for (int k = 0; k < numAColumns; ++k) {
          int a = A[i * numAColumns + k];
          int b = B[k * numBColumns + j];
          value += a * b;
        }
        C[i * numCColumns + j] = value;
      }
    }

     sdkStopTimer(&timer);
     timeOnCPU = sdkGetTimerValue(&timer);
     sdkDeleteTimer(&timer);
     timer = NULL;
  };

  auto cleanup = [&]() {
    // code
    if (deviceC) {
      clReleaseMemObject(deviceC);
      deviceC = NULL;
    }

    if (deviceB) {
      clReleaseMemObject(deviceB);
      deviceB = NULL;
    }

    if (deviceA) {
      clReleaseMemObject(deviceA);
      deviceA = NULL;
    }

    if (oclKernel) {
      clReleaseKernel(oclKernel);
      oclKernel = NULL;
    }

    if (oclProgram) {
      clReleaseProgram(oclProgram);
      oclProgram = NULL;
    }

    if (oclCommandQueue) {
      clReleaseCommandQueue(oclCommandQueue);
      oclCommandQueue = NULL;
    }

    if (oclContext) {
      clReleaseContext(oclContext);
      oclContext = NULL;
    }
  };

  // variable declarations
  int numARows = BLOCK_WIDTH;
  int numAColumns = BLOCK_WIDTH;
  int numBRows = BLOCK_WIDTH;
  int numBColumns = BLOCK_WIDTH;

  int numCRows = numARows;
  int numCColumns = numBColumns;

  int numGoldRows = numARows;
  int numGoldColumns = numBColumns;

  int sizeA = numARows * numAColumns * sizeof(int);
  int sizeB = numBRows * numBColumns * sizeof(int);
  int sizeC = numCRows * numCColumns * sizeof(int);
  int sizeGold = numGoldRows * numGoldColumns * sizeof(int);

  cl_int result;

  // code

  // host memory allocation
  hostA.resize(numARows * numAColumns);
  if (hostA.empty()) {
    std::cerr << "Host Memory allocation failed for hostA matrix.\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  hostB.resize(numBRows * numBColumns);
  if (hostB.empty()) {
    std::cerr << "Host Memory allocation failed for hostB matrix.\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  hostC.resize(numCRows * numCColumns);
  if (hostC.empty()) {
    std::cerr << "Host Memory allocation failed for hostC matrix.\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  gold.resize(numGoldRows * numGoldColumns);
  if (gold.empty()) {
    std::cerr << "Host Memory allocation failed for gold matrix.\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // printing matrix dimensions and sizes
  std::cout << "The Dimensions Of Matrix hostA Are : " << numARows << " x "
            << numAColumns << "\n";
  std::cout << "The Dimensions Of Matrix hostB Are : " << numBRows << " x "
            << numBColumns << "\n";
  std::cout << "The Dimensions Of Matrix hostC Are : " << numCRows << " x "
            << numCColumns << "\n";
  std::cout << "The Dimensions Of Matrix gold Are : " << numGoldRows << " x "
            << numGoldColumns << "\n";

  std::cout << "Size Of Matrix hostA = " << sizeA << "\n";
  std::cout << "Size Of Matrix hostB = " << sizeB << "\n";
  std::cout << "Size Of Matrix hostC = " << sizeC << "\n";
  std::cout << "Size Of Matrix gold = " << sizeGold << "\n";

  // Fill source matrices
  InitA(hostA, numARows, numAColumns);
  InitB(hostB, numBRows, numBColumns);

  // get OpenCL supporting platform's ID
  result = clGetPlatformIDs(1, &oclPlatformID, NULL);
  if (result != CL_SUCCESS) {
    std::cerr << "clGetPlatformIDs() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // get OpenCL supporting CPU device's ID
  result =
      clGetDeviceIDs(oclPlatformID, CL_DEVICE_TYPE_GPU, 1, &oclDeviceID, NULL);

  if (result != CL_SUCCESS) {
    std::cerr << "clGetDeviceIDs() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // create OpenCL compute context
  oclContext = clCreateContext(NULL, 1, &oclDeviceID, NULL, NULL, &result);
  if (result != CL_SUCCESS) {
    std::cerr << "clCreateContext() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // create command queue
  oclCommandQueue = clCreateCommandQueue(oclContext, oclDeviceID, 0, &result);
  if (result != CL_SUCCESS) {
    std::cerr << "clCreateCommandQueue() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // create OpenCL program from source
  oclProgram = clCreateProgramWithSource(oclContext, 1, &oclSourceCode, NULL,
                                         &result);

  if (result != CL_SUCCESS) {
    std::cerr << "clCreateProgramWithSource() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // build OpenCL program
  result = clBuildProgram(oclProgram, 0, NULL, NULL, NULL, NULL);
  if (result != CL_SUCCESS) {
    size_t len;
    char buffer[2048];
    clGetProgramBuildInfo(oclProgram, oclDeviceID, CL_PROGRAM_BUILD_LOG,
                          sizeof(buffer), buffer, &len);
    std::cerr << "Program Build Log : " << buffer << "\n";
    std::cerr << "clBuildProgram() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // create OpenCL kernel by passing kernel function name that we used
  // in .cl file

  oclKernel = clCreateKernel(oclProgram, "matMulGPU", &result);

  if (result != CL_SUCCESS) {
    std::cerr << "clCreateKernel() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // device memory allocation
  deviceA = clCreateBuffer(oclContext, CL_MEM_READ_ONLY, sizeA, NULL, &result);
  if (result != CL_SUCCESS) {
    std::cerr << "clCreateBuffer() Failed For 1st Input Matrix : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  deviceB = clCreateBuffer(oclContext, CL_MEM_READ_ONLY, sizeB, NULL, &result);
  if (result != CL_SUCCESS) {
    std::cerr << "clCreateBuffer() Failed For 2nd Input Matrix : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  deviceC =
      clCreateBuffer(oclContext, CL_MEM_WRITE_ONLY, sizeC, NULL, &result);
  if (result != CL_SUCCESS) {
    std::cerr << "clCreateBuffer() Failed For Output Matrix : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // set kernel arguments

  result = clSetKernelArg(oclKernel, 0, sizeof(cl_mem), (void*)&deviceA);
  if (result != CL_SUCCESS) {
    std::cerr << "clSetKernelArg() Failed For 1st Argument : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  result = clSetKernelArg(oclKernel, 1, sizeof(cl_mem), (void*)&deviceB);
  if (result != CL_SUCCESS) {
    std::cerr << "clSetKernelArg() Failed For 2nd Argument : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  result = clSetKernelArg(oclKernel, 2, sizeof(cl_mem), (void*)&deviceC);
  if (result != CL_SUCCESS) {
    std::cerr << "clSetKernelArg() Failed For 3rd Argument : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  result = clSetKernelArg(oclKernel, 3, sizeof(cl_int), (void*)&numARows);
  if (result != CL_SUCCESS) {
    std::cerr << "clSetKernelArg() Failed For 4th Argument : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  result = clSetKernelArg(oclKernel, 4, sizeof(cl_int), (void*)&numAColumns);
  if (result != CL_SUCCESS) {
    std::cerr << "clSetKernelArg() Failed For 5th Argument : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  result = clSetKernelArg(oclKernel, 5, sizeof(cl_int), (void*)&numBColumns);
  if (result != CL_SUCCESS) {
    std::cerr << "clSetKernelArg() Failed For 6th Argument : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  result = clSetKernelArg(oclKernel, 6, sizeof(cl_int), (void*)&numCColumns);
  if (result != CL_SUCCESS) {
    std::cerr << "clSetKernelArg() Failed For 7th Argument : " << result
              << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // write input device buffer to device memory
  result = clEnqueueWriteBuffer(oclCommandQueue, deviceA, CL_FALSE, 0, sizeA,
                                hostA.data(), 0, NULL, NULL);
  if (result != CL_SUCCESS) {
    std::cerr << "clEnqueueWriteBuffer() Failed For 1st Input Device Buffer : "
              << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  result = clEnqueueWriteBuffer(oclCommandQueue, deviceB, CL_FALSE, 0, sizeB,
                                hostB.data(), 0, NULL, NULL);
  if (result != CL_SUCCESS) {
    std::cerr << "clEnqueueWriteBuffer() Failed For 2nd Input Device Buffer : "
              << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // kernel configuration
  size_t globalWorkSize[2];
  globalWorkSize[0] = BLOCK_WIDTH;
  globalWorkSize[1] = BLOCK_WIDTH;

  // start timer
  StopWatchInterface *timer = NULL;
  sdkCreateTimer(&timer);
  sdkStartTimer(&timer);

  result = clEnqueueNDRangeKernel(oclCommandQueue, oclKernel, 2, NULL,
                                  globalWorkSize, NULL, 0, NULL, NULL);
  if (result != CL_SUCCESS) {
    std::cerr << "clEnqueueNDRangeKernel() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // finish OpenCL command queue
  clFinish(oclCommandQueue);

  // stop timer
  sdkStopTimer(&timer);
  timeOnGPU = sdkGetTimerValue(&timer);
  sdkDeleteTimer(&timer);

  // read back result from the device (i.e from deviceOutput) into cpu
  // variable (i.e hostOutput)
  result = clEnqueueReadBuffer(oclCommandQueue, deviceC, CL_TRUE, 0, sizeC,
                               hostC.data(), 0, NULL, NULL);
  if (result != CL_SUCCESS) {
    std::cerr << "clEnqueueReadBuffer() Failed : " << result << "\n";
    cleanup();
    exit(EXIT_FAILURE);
  }

  // matrix multiplication on host
  matMulCPU(hostA, hostB, gold, numARows, numAColumns, numBColumns,
            numCColumns);

  // comparison
  int breakValue = -1;
  bool bAccuracy = true;
  for (int i = 0; i < numCRows * numCColumns; i++) {
    int val1 = gold[i];
    int val2 = hostC[i];
    if (val1 != val2) {
      bAccuracy = false;
      breakValue = i;
      break;
    }
  }

  char str[128];
  if (bAccuracy == false)
    sprintf(str,
            "Comparison of CPU and GPU Matrix Multiplication is not accurate "
            "at array index %d",
            breakValue);
  else
    sprintf(str,
            "Comparison of CPU and GPU Matrix Multiplication is accurate");

  std::cout << "Time taken for Matrix Multiplication on CPU = " << timeOnCPU
            << "\n";
  std::cout << "Time taken for Matrix Multiplication on GPU = " << timeOnGPU
            << "\n";
  std::cout << str << "\n";

  // cleanup
  cleanup();

  return 0;
}
