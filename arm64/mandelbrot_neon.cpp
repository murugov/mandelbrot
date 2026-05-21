#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <arm_neon.h>

typedef unsigned char byte;

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_RESET "\x1b[0m"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define MAX_ITER 256


static inline void mandelbrot_neon(float* cx_arr, float* cy_arr, int* iters)
{
    float32x4_t cx = vld1q_f32(cx_arr);
    float32x4_t cy = vld1q_f32(cy_arr);
    float32x4_t zx = vdupq_n_f32(0.0f);
    float32x4_t zy = vdupq_n_f32(0.0f);
    
    int iter0 = MAX_ITER, iter1 = MAX_ITER, iter2 = MAX_ITER, iter3 = MAX_ITER;
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        float32x4_t zx2 = vmulq_f32(zx, zx);
        float32x4_t zy2 = vmulq_f32(zy, zy);
        
        float32x4_t z2 = vaddq_f32(zx2, zy2);
        
        uint32x4_t mask = vcgtq_f32(z2, vdupq_n_f32(4.0f));
        
        if (vgetq_lane_u32(mask, 0) && iter0 == MAX_ITER) iter0 = iter;
        if (vgetq_lane_u32(mask, 1) && iter1 == MAX_ITER) iter1 = iter;
        if (vgetq_lane_u32(mask, 2) && iter2 == MAX_ITER) iter2 = iter;
        if (vgetq_lane_u32(mask, 3) && iter3 == MAX_ITER) iter3 = iter;
        
        if (iter0 != MAX_ITER && iter1 != MAX_ITER && 
            iter2 != MAX_ITER && iter3 != MAX_ITER) break;
        
        float32x4_t zxzy = vmulq_f32(zx, zy);
        zx = vaddq_f32(vsubq_f32(zx2, zy2), cx);
        zy = vaddq_f32(vmulq_n_f32(zxzy, 2.0f), cy);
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
    
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Mandelbrot");
    
    Color* pixels = (Color*)calloc(SCREEN_WIDTH * SCREEN_HEIGHT, sizeof(Color));
    if (pixels == NULL)
    {
        printf(ANSI_COLOR_RED "Failed to allocate memory for pixels!\n" ANSI_COLOR_RESET);
        CloseWindow();
        return -1;
    }
    
    Image placeholder = GenImageColor(SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
    Texture2D mandelbrotTexture = LoadTextureFromImage(placeholder);
    UnloadImage(placeholder);
    
    int* iters = (int*)calloc(4, sizeof(int));
    if (iters == NULL)
    {
        printf(ANSI_COLOR_RED "Failed to allocate memory for iters!\n" ANSI_COLOR_RESET);
        return NULL;
    }

    while (!WindowShouldClose())
    {
        if (IsKeyDown(KEY_RIGHT))
            offsetX += 0.5f * scale * 10;
        else if (IsKeyDown(KEY_LEFT))
            offsetX -= 0.5f * scale * 10;
        else if (IsKeyDown(KEY_DOWN))
            offsetY += 0.5f * scale * 10;
        else if (IsKeyDown(KEY_UP))
            offsetY -= 0.5f * scale * 10;
        
        if (IsKeyDown(KEY_EQUAL))
        {
            float centerX = offsetX + (SCREEN_WIDTH / 2) * scale;
            float centerY = offsetY + (SCREEN_HEIGHT / 2) * scale;
            scale *= 0.95f;
            offsetX = centerX - (SCREEN_WIDTH / 2) * scale;
            offsetY = centerY - (SCREEN_HEIGHT / 2) * scale;
        }
        else if (IsKeyDown(KEY_MINUS))
        {
            float centerX = offsetX + (SCREEN_WIDTH / 2) * scale;
            float centerY = offsetY + (SCREEN_HEIGHT / 2) * scale;
            scale /= 0.95f;
            offsetX = centerX - (SCREEN_WIDTH / 2) * scale;
            offsetY = centerY - (SCREEN_HEIGHT / 2) * scale;
        }
        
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
                
                mandelbrot_neon(cx_arr, cy_arr, iters);
                if (iters == NULL)
                {
                    free(pixels);
                    CloseWindow();
                    return -2;
                }
                
                for (int i = 0; i < 4; i++)
                {
                    int iter = iters[i];
                    
                    int brightness = (iter * 255) / MAX_ITER;
                    int isInside = (iter == MAX_ITER);
                    
                    pixels[py * SCREEN_WIDTH + (px + i)] = (Color){
                        (byte)(brightness * (1 - isInside)),
                        (byte)(((brightness * 2) % 255) * (1 - isInside)),
                        (byte)(((brightness * 16) % 255) * (1 - isInside)),
                        255
                    };
                }
            }
        }
        clock_t finish = clock();
        
        UpdateTexture(mandelbrotTexture, pixels);
        
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(mandelbrotTexture, 0, 0, WHITE);
        DrawText(TextFormat("FPS: %d", (int)(1 / ((double)(finish - start) / CLOCKS_PER_SEC))), 10, 10, 20, GREEN);
        EndDrawing();
    }
    
    UnloadTexture(mandelbrotTexture);
    free(iters);
    free(pixels);
    CloseWindow();
    
    return 0;
}