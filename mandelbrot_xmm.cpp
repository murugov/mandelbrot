#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <immintrin.h>

typedef unsigned char byte;

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define MAX_ITER 256


static inline void mandelbrot_xmm(float* cx_arr, float* cy_arr, int* iters)
{
    __m128 cx = _mm_loadu_ps(cx_arr);
    __m128 cy = _mm_loadu_ps(cy_arr);
    __m128 zx = _mm_set1_ps(0.0f);
    __m128 zy = _mm_set1_ps(0.0f);
    
    int iter0 = MAX_ITER, iter1 = MAX_ITER, iter2 = MAX_ITER, iter3 = MAX_ITER;
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        __m128 zx2 = _mm_mul_ps(zx, zx);
        __m128 zy2 = _mm_mul_ps(zy, zy);
        
        __m128 z2 = _mm_add_ps(zx2, zy2);
        
        __m128i mask = _mm_castps_si128(_mm_cmpgt_ps(z2, _mm_set1_ps(4.0f)));            
        
        if (_mm_extract_epi32(mask, 0) && iter0 == MAX_ITER) iter0 = iter;
        if (_mm_extract_epi32(mask, 1) && iter1 == MAX_ITER) iter1 = iter;
        if (_mm_extract_epi32(mask, 2) && iter2 == MAX_ITER) iter2 = iter;
        if (_mm_extract_epi32(mask, 3) && iter3 == MAX_ITER) iter3 = iter;
        
        if (iter0 != MAX_ITER && iter1 != MAX_ITER && 
            iter2 != MAX_ITER && iter3 != MAX_ITER) break;
        
        __m128 zxzy = _mm_mul_ps(zx, zy);
        zx = _mm_add_ps(_mm_sub_ps(zx2, zy2), cx);
        zy = _mm_add_ps(_mm_mul_ps(zxzy, _mm_set1_ps(2.0f)), cy);
    }
    
    iters[0] = iter0;
    iters[1] = iter1;
    iters[2] = iter2;
    iters[3] = iter3;
}

int main(void)
{
    float offsetX = -2.0f;
    float offsetY = -1.2f;
    float scale = 3.0f / SCREEN_WIDTH;
    
    int* iters = (int*)calloc(4, sizeof(int));
    if (iters == NULL)
    {
        printf("Failed to allocate memory for iters!\n");
        return -1;
    }

    while (true)
    {   
        clock_t start = clock();
        for (int py = 0; py < SCREEN_HEIGHT; py++)
        {
            for (int px = 0; px < SCREEN_WIDTH; px += 4)
            {
                float __attribute__((aligned(16))) cx_arr[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cy_arr[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                
                for (int i = 0; i < 4; i++)
                {
                    cx_arr[i] = offsetX + (px + i) * scale;
                    cy_arr[i] = offsetY + py * scale;
                }
                
                mandelbrot_xmm(cx_arr, cy_arr, iters);
                volatile int tmp_iters = iters[0];
            }
        }
        clock_t end = clock();
        
        printf("\rFPS: %d", (int)(1 / ((double)(end - start) / CLOCKS_PER_SEC)));
        fflush(stdout);
    }
    
    printf("\n");
    free(iters);
    
    return 0;
}