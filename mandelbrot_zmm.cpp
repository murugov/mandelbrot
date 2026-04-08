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


static inline void mandelbrot_zmm(float* cx_arr, float* cy_arr, int* iters)
{
    __m512 cx = _mm512_loadu_ps(cx_arr);
    __m512 cy = _mm512_loadu_ps(cy_arr);
    __m512 zx = _mm512_setzero_ps();
    __m512 zy = _mm512_setzero_ps();
    
    __m512i iter_counts = _mm512_set1_epi32(MAX_ITER);
    __mmask16 active_mask = 0xFFFF;
    
    __m512 four = _mm512_set1_ps(4.0f);
    __m512 two  = _mm512_set1_ps(2.0f);
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        __m512 zx2 = _mm512_mul_ps(zx, zx);
        __m512 zy2 = _mm512_mul_ps(zy, zy);
        __m512 z2  = _mm512_add_ps(zx2, zy2);
        
        __mmask16 exit_mask = _mm512_cmp_ps_mask(z2, four, _CMP_GT_OQ);
        exit_mask &= active_mask;
        
        if (exit_mask)
        {
            __m512i iter_vec = _mm512_set1_epi32(iter);
            iter_counts = _mm512_mask_blend_epi32(exit_mask, iter_counts, iter_vec);
            active_mask &= ~exit_mask;
        }
        
        if (active_mask == 0) break;
        
        __m512 zxzy = _mm512_mul_ps(zx, zy);
        __m512 new_zx = _mm512_add_ps(_mm512_sub_ps(zx2, zy2), cx);
        __m512 new_zy = _mm512_add_ps(_mm512_mul_ps(zxzy, two), cy);
        
        zx = _mm512_mask_blend_ps(active_mask, zx, new_zx);
        zy = _mm512_mask_blend_ps(active_mask, zy, new_zy);
    }
    
    _mm512_storeu_si512((__m512i*)iters, iter_counts);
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
            for (int px = 0; px < SCREEN_WIDTH; px += 16)
            {
                float __attribute__((aligned(16))) cx_arr[16] = {0.0f, 0.0f, 0.0f, 0.0f,
                                                                 0.0f, 0.0f, 0.0f, 0.0f,
                                                                 0.0f, 0.0f, 0.0f, 0.0f,
                                                                 0.0f, 0.0f, 0.0f, 0.0f
                };
                float __attribute__((aligned(16))) cy_arr[16] = {0.0f, 0.0f, 0.0f, 0.0f,
                                                                 0.0f, 0.0f, 0.0f, 0.0f,
                                                                 0.0f, 0.0f, 0.0f, 0.0f,
                                                                 0.0f, 0.0f, 0.0f, 0.0f
                };
                
                for (int i = 0; i < 16; i++)
                {
                    cx_arr[i] = offsetX + (px + i) * scale;
                    cy_arr[i] = offsetY + py * scale;
                }
                
                mandelbrot_zmm(cx_arr, cy_arr, iters);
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