// OpenCL Kernel for Sine Wave Generation
__kernel void sineWaveKernel(__global float* pos, unsigned int width, unsigned int height, float time)
{
    unsigned int i = get_global_id(0);
    unsigned int j = get_global_id(1);
    
    if (i >= width || j >= height)
        return;
    
    float u = (float)i / (float)width;
    float v = (float)j / (float)height;
    
    u = u * 2.0f - 1.0f;
    v = v * 2.0f - 1.0f;
    
    float frequency = 4.0f;
    float w = sin(u * frequency + time) * cos(v * frequency + time) * 0.5f;
    
    unsigned int baseIndex = (i * height + j) * 4;
    pos[baseIndex + 0] = u;
    pos[baseIndex + 1] = w;
    pos[baseIndex + 2] = v;
    pos[baseIndex + 3] = 1.0f;
}
