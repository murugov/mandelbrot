#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

typedef unsigned char byte;

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define MAX_ITER 256


static inline void mandelbrot(float* cx_arr, float* cy_arr, int* iters)
{
    for (int i = 0; i < 4; i++) iters[i] = MAX_ITER;

    float x[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    float y[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        for (int i = 0; i < 4; i++)
        {
            if (iters[i] != MAX_ITER) continue;
            
            float x2 = x[i] * x[i];
            float y2 = y[i] * y[i];
            
            if (x2 + y2 > 4.0f)
            {
                iters[i] = iter;
                continue;
            }
            
            float xy = x[i] * y[i];
            x[i] =  x2 - y2 + cx_arr[i];
            y[i] = 2.0f * xy + cy_arr[i];
        }
    }
    return;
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

    printf("Calculating Mandelbrot set... Press Ctrl+C to exit\n\n");

    while (true)
    {
        clock_t start = clock();
        for (int py = 0; py < SCREEN_HEIGHT; py++)
        {
            for (int px = 0; px < SCREEN_WIDTH; px += 4)
            {
                float cx_arr[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float cy_arr[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                
                for (int i = 0; i < 4; i++)
                {
                    cx_arr[i] = offsetX + (px + i) * scale;
                    cy_arr[i] = offsetY + py * scale;
                }
                
                mandelbrot(cx_arr, cy_arr, iters);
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