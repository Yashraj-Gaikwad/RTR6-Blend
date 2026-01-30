#ifndef SPHERE_H
#define SPHERE_H

#import <Foundation/Foundation.h>
#include <math.h>
#include <string.h>

#define VDG_PI 3.14159265358979323846f

@interface SphereGenerator : NSObject
{
    float sphere_vertices[1146];
    float sphere_normals[1146];
    float sphere_textures[764];
    unsigned short sphere_elements[2280];
    
    unsigned int numSphereVertices;
    unsigned int numSphereElements;
}

- (void)makeSphere:(float)fRadius slices:(int)iSlices stacks:(int)iStacks;
- (void)getSphereVertexData:(float *)vertices normals:(float *)normals textures:(float *)textures elements:(unsigned short *)elements;
- (unsigned int)getNumberOfSphereVertices;
- (unsigned int)getNumberOfSphereElements;

@end

@implementation SphereGenerator

- (id)init
{
    self = [super init];
    if (self)
    {
        numSphereVertices = 0;
        numSphereElements = 0;
        memset(sphere_vertices, 0, sizeof(sphere_vertices));
        memset(sphere_normals, 0, sizeof(sphere_normals));
        memset(sphere_textures, 0, sizeof(sphere_textures));
        memset(sphere_elements, 0, sizeof(sphere_elements));
    }
    return self;
}

- (void)normalizeVector:(float *)v
{
    float squaredVectorLength = (v[0] * v[0]) + (v[1] * v[1]) + (v[2] * v[2]);
    float squareRootOfSquaredVectorLength = sqrtf(squaredVectorLength);
    
    v[0] = v[0] * 1.0f / squareRootOfSquaredVectorLength;
    v[1] = v[1] * 1.0f / squareRootOfSquaredVectorLength;
    v[2] = v[2] * 1.0f / squareRootOfSquaredVectorLength;
}

- (int)isFoundIdentical:(float)val1 val2:(float)val2 diff:(float)diff
{
    if(fabsf(val1 - val2) < diff)
        return 1;
    else
        return 0;
}

- (void)addTriangleToSphere:(float[4][3])vertex normal:(float[4][3])normal texture:(float[4][2])texture
{
    const float diff = 0.00001f;
    int i, j;
    
    [self normalizeVector:normal[0]];
    [self normalizeVector:normal[1]];
    [self normalizeVector:normal[2]];
    
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < numSphereVertices; j++)
        {
            if ([self isFoundIdentical:sphere_vertices[j * 3] val2:vertex[i][0] diff:diff] &&
                [self isFoundIdentical:sphere_vertices[(j * 3) + 1] val2:vertex[i][1] diff:diff] &&
                [self isFoundIdentical:sphere_vertices[(j * 3) + 2] val2:vertex[i][2] diff:diff] &&
                
                [self isFoundIdentical:sphere_normals[j * 3] val2:normal[i][0] diff:diff] &&
                [self isFoundIdentical:sphere_normals[(j * 3) + 1] val2:normal[i][1] diff:diff] &&
                [self isFoundIdentical:sphere_normals[(j * 3) + 2] val2:normal[i][2] diff:diff] &&
                
                [self isFoundIdentical:sphere_textures[j * 2] val2:texture[i][0] diff:diff] &&
                [self isFoundIdentical:sphere_textures[(j * 2) + 1] val2:texture[i][1] diff:diff])
            {
                sphere_elements[numSphereElements] = j;
                numSphereElements++;
                break;
            }
        }
        
        if (j == numSphereVertices && numSphereVertices < 382 && numSphereElements < 2280)
        {
            sphere_vertices[numSphereVertices * 3] = vertex[i][0];
            sphere_vertices[(numSphereVertices * 3) + 1] = vertex[i][1];
            sphere_vertices[(numSphereVertices * 3) + 2] = vertex[i][2];
            
            sphere_normals[numSphereVertices * 3] = normal[i][0];
            sphere_normals[(numSphereVertices * 3) + 1] = normal[i][1];
            sphere_normals[(numSphereVertices * 3) + 2] = normal[i][2];
            
            sphere_textures[numSphereVertices * 2] = texture[i][0];
            sphere_textures[(numSphereVertices * 2) + 1] = texture[i][1];
            
            sphere_elements[numSphereElements] = numSphereVertices;
            numSphereElements++;
            numSphereVertices++;
        }
    }
}

- (void)makeSphere:(float)fRadius slices:(int)iSlices stacks:(int)iStacks
{
    float drho = VDG_PI / (float)iStacks;
    float dtheta = 2.0f * VDG_PI / (float)iSlices;
    float ds = 1.0f / (float)iSlices;
    float dt = 1.0f / (float)iStacks;
    float t = 1.0f;
    float s = 0.0f;
    int i = 0;
    int j = 0;
    
    numSphereVertices = 0;
    numSphereElements = 0;
    
    for (i = 0; i < iStacks; i++)
    {
        float rho = (float)i * drho;
        float srho = sinf(rho);
        float crho = cosf(rho);
        float srhodrho = sinf(rho + drho);
        float crhodrho = cosf(rho + drho);
        
        s = 0.0f;
        
        float vertex[4][3];
        float normal[4][3];
        float texture[4][2];
        
        for (j = 0; j < iSlices; j++)
        {
            float theta = (j == iSlices) ? 0.0f : (float)j * dtheta;
            float stheta = -sinf(theta);
            float ctheta = cosf(theta);
            
            float x = stheta * srho;
            float y = ctheta * srho;
            float z = crho;
            
            texture[0][0] = s;
            texture[0][1] = t;
            normal[0][0] = x;
            normal[0][1] = y;
            normal[0][2] = z;
            vertex[0][0] = x * fRadius;
            vertex[0][1] = y * fRadius;
            vertex[0][2] = z * fRadius;
            
            x = stheta * srhodrho;
            y = ctheta * srhodrho;
            z = crhodrho;
            
            texture[1][0] = s;
            texture[1][1] = t - dt;
            normal[1][0] = x;
            normal[1][1] = y;
            normal[1][2] = z;
            vertex[1][0] = x * fRadius;
            vertex[1][1] = y * fRadius;
            vertex[1][2] = z * fRadius;
            
            theta = ((j + 1) == iSlices) ? 0.0f : (float)(j + 1) * dtheta;
            stheta = -sinf(theta);
            ctheta = cosf(theta);
            
            x = stheta * srho;
            y = ctheta * srho;
            z = crho;
            
            s += ds;
            texture[2][0] = s;
            texture[2][1] = t;
            normal[2][0] = x;
            normal[2][1] = y;
            normal[2][2] = z;
            vertex[2][0] = x * fRadius;
            vertex[2][1] = y * fRadius;
            vertex[2][2] = z * fRadius;
            
            x = stheta * srhodrho;
            y = ctheta * srhodrho;
            z = crhodrho;
            
            texture[3][0] = s;
            texture[3][1] = t - dt;
            normal[3][0] = x;
            normal[3][1] = y;
            normal[3][2] = z;
            vertex[3][0] = x * fRadius;
            vertex[3][1] = y * fRadius;
            vertex[3][2] = z * fRadius;
            
            [self addTriangleToSphere:vertex normal:normal texture:texture];
            
            vertex[0][0] = vertex[1][0];
            vertex[0][1] = vertex[1][1];
            vertex[0][2] = vertex[1][2];
            normal[0][0] = normal[1][0];
            normal[0][1] = normal[1][1];
            normal[0][2] = normal[1][2];
            texture[0][0] = texture[1][0];
            texture[0][1] = texture[1][1];
            
            vertex[1][0] = vertex[3][0];
            vertex[1][1] = vertex[3][1];
            vertex[1][2] = vertex[3][2];
            normal[1][0] = normal[3][0];
            normal[1][1] = normal[3][1];
            normal[1][2] = normal[3][2];
            texture[1][0] = texture[3][0];
            texture[1][1] = texture[3][1];
            
            [self addTriangleToSphere:vertex normal:normal texture:texture];
        }
        t -= dt;
    }
}

- (void)getSphereVertexData:(float *)vertices normals:(float *)normals textures:(float *)textures elements:(unsigned short *)elements
{
    memcpy(vertices, sphere_vertices, sizeof(sphere_vertices));
    memcpy(normals, sphere_normals, sizeof(sphere_normals));
    memcpy(textures, sphere_textures, sizeof(sphere_textures));
    memcpy(elements, sphere_elements, sizeof(sphere_elements));
}

- (unsigned int)getNumberOfSphereVertices
{
    return numSphereVertices;
}

- (unsigned int)getNumberOfSphereElements
{
    return numSphereElements;
}

@end

#endif
