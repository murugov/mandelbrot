#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

typedef unsigned char byte;

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define MAX_ITER 256


static inline int mandelbrot(float cx, float cy)
{
    float x = 0.0f, y = 0.0f;
    
    for (int iter = 0; iter <= MAX_ITER; iter++)
    {
        float x2 = x * x;
        float y2 = y * y;
        
        if (x2 + y2 > 4.0f)
            return iter;
        
        float xy = x * y;
        x = x2 - y2 + cx;
        y = 2.0f * xy + cy;
    }
    
    return MAX_ITER;
}


int main(void)
{
    float offsetX = -2.0f;
    float offsetY = -1.2f;
    float scale = 3.0f / SCREEN_WIDTH;
    
    printf("Calculating Mandelbrot set... Press Ctrl+C to exit\n\n");
        
    while (true)
    {
        clock_t start = clock();
        for (int py = 0; py < SCREEN_HEIGHT; py++)
        {
            for (int px = 0; px < SCREEN_WIDTH; px++)
            {
                float cx = offsetX + px * scale;
                float cy = offsetY + py * scale;
                
                volatile int iter = mandelbrot(cx, cy);
            }
        }
        clock_t end = clock();

        printf("\rFPS: %d", (int)(1 / ((double)(end - start) / CLOCKS_PER_SEC)));
        fflush(stdout);
    }

    printf("\n");

    return 0;
}