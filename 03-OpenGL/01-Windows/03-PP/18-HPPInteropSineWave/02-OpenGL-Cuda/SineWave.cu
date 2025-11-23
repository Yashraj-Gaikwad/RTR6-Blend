// Cuda Kernel
__global__ void sineWaveKernel(float4 *pos, unsigned int width, unsigned int height, float time)
{

	// code
	unsigned int i = blockIdx.x * blockDim.x + threadIdx.x;
	unsigned int j = blockIdx.y * blockDim.y + threadIdx.y;
	
    float u = (float)i / (float)width;
    float v = (float)j / (float)height;
                
    u = u * 2.0f - 1.0f;
    v = v * 2.0f - 1.0f;

    float frequency = 4.0f;
    float w = sinf(u * frequency + time) * cosf(v * frequency + time) * 0.5f;
	
    pos[j * width + i] = make_float4(u, w, v, 1.0f);

}

void sineWaveOnGPU(float4 *pos, unsigned int width, unsigned int height, float time)
{
    #define BLOCK_WIDTH 8
    #define BLOCK_HEIGHT 8
   
    // Step 3 - Run Cuda Kernel
    dim3 dimGrid = dim3((int) ceil ((int)width / (int) BLOCK_WIDTH), (int) ceil ((int)height / (int) BLOCK_HEIGHT), 1); 	// Atleast 256 threads in 1 block
        
    dim3 dimBlock = dim3(BLOCK_WIDTH, BLOCK_HEIGHT, 1);		// no. of threads in x,y,z axis

    // Step 4 - Call kernel 
    sineWaveKernel <<< dimGrid, dimBlock >>> (pos, width, height, time);

}
