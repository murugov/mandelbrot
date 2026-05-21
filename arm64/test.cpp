#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>1q
#include <string.h>
#include <math.h>
#include <arm_neon.h>

typedef unsigned char byte;

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_RESET "\x1b[0m"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define MAX_ITER 256

struct xmm_t
{
    float* cx_arr;
    float* cy_arr;
    int* iters;
};


static inline void mandelbrot_neon(xmm_t* xmm1, xmm_t* xmm2)
{
    float32x4_t cx1 = vld_f32(xmm1->cx_arr);
    float32x4_t cx2 = vld1q_f32(xmm2->cx_arr);
    float32x4_t cy1 = vld1q_f32(xmm1->cy_arr);
    float32x4_t cy2 = vld1q_f32(xmm2->cy_arr);
    
    float32x4_t zx1 = vdupq_n_f32(0.0f);
    float32x4_t zx2 = vdupq_n_f32(0.0f);
    float32x4_t zy1 = vdupq_n_f32(0.0f);
    float32x4_t zy2 = vdupq_n_f32(0.0f);
    
    int32x4_t iters1 = vdupq_n_s32(MAX_ITER);
    int32x4_t iters2 = vdupq_n_s32(MAX_ITER);
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        float32x4_t zx1_2 = vmulq_f32(zx1, zx1);
        float32x4_t zx2_2 = vmulq_f32(zx2, zx2);
        float32x4_t zy1_2 = vmulq_f32(zy1, zy1);
        float32x4_t zy2_2 = vmulq_f32(zy2, zy2);
        
        float32x4_t z1_2 = vaddq_f32(zx1_2, zy1_2);
        float32x4_t z2_2 = vaddq_f32(zx2_2, zy2_2);
        
        uint32x4_t mask1 = vcgtq_f32(z1_2, vdupq_n_f32(4.0f));
        uint32x4_t mask2 = vcgtq_f32(z2_2, vdupq_n_f32(4.0f));
        
        int32x4_t current_iter = vdupq_n_s32(iter);
        
        uint32x4_t need_update1 = vandq_u32(mask1, vceqq_s32(iters1, vdupq_n_s32(MAX_ITER)));
        uint32x4_t need_update2 = vandq_u32(mask2, vceqq_s32(iters2, vdupq_n_s32(MAX_ITER)));
        
        iters1 = vbslq_s32(need_update1, current_iter, iters1);
        iters2 = vbslq_s32(need_update2, current_iter, iters2);
        
        uint32x4_t still_active1 = vceqq_s32(iters1, vdupq_n_s32(MAX_ITER));
        uint32x4_t still_active2 = vceqq_s32(iters2, vdupq_n_s32(MAX_ITER));
        
        if (vaddvq_u32(still_active1) == 0 && vaddvq_u32(still_active2) == 0) break;
        
        float32x4_t zxzy1 = vmulq_f32(zx1, zy1);
        float32x4_t zxzy2 = vmulq_f32(zx2, zy2);
        
        zx1 = vaddq_f32(vsubq_f32(zx1_2, zy1_2), cx1);
        zx2 = vaddq_f32(vsubq_f32(zx2_2, zy2_2), cx2);
        zy1 = vaddq_f32(vmulq_n_f32(zxzy1, 2.0f), cy1);
        zy2 = vaddq_f32(vmulq_n_f32(zxzy2, 2.0f), cy2);
    }
    
    vst1q_s32(xmm1->iters, iters1);
    vst1q_s32(xmm2->iters, iters2);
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
    
    int* iters1 = (int*)calloc(4, sizeof(int));
    if (iters1 == NULL)
    {
        printf(ANSI_COLOR_RED "Failed to allocate memory for iters1!\n" ANSI_COLOR_RESET);
        return NULL;
    }
    int* iters2 = (int*)calloc(4, sizeof(int));
    if (iters2 == NULL)
    {
        printf(ANSI_COLOR_RED "Failed to allocate memory for iters2!\n" ANSI_COLOR_RESET);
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
        
        for (int py = 0; py < SCREEN_HEIGHT; py += 2)
        {
            for (int px = 0; px < SCREEN_WIDTH; px += 4)
            {
                float __attribute__((aligned(16))) cx_arr1[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cx_arr2[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cy_arr1[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cy_arr2[4] = {0.0f, 0.0f, 0.0f, 0.0f};

                for (int i = 0; i < 4; i++)
                {
                    cx_arr1[i] = offsetX + (px + i) * scale;
                    cx_arr2[i] = offsetX + (px + i) * scale;
                    cy_arr1[i] = offsetY + py * scale;
                    cy_arr2[i] = offsetY + (py + 1) * scale;
                }

                xmm_t xmm1 = {cx_arr1, cy_arr1, iters1};
                xmm_t xmm2 = {cx_arr2, cy_arr2, iters2};
                mandelbrot_neon(&xmm1, &xmm2);

                if (xmm1.iters == NULL)
                {
                    free(pixels);
                    CloseWindow();
                    return -2;
                }

                if (xmm2.iters == NULL)
                {
                    free(pixels);
                    CloseWindow();
                    return -2;
                }
                
                for (int i = 0; i < 4; i++)
                {
                    int iter1 = xmm1.iters[i];
                    int iter2 = xmm2.iters[i];
                    
                    int brightness1 = (iter1 * 255) / MAX_ITER;
                    int brightness2 = (iter2 * 255) / MAX_ITER;
                    int isInside1 = (iter1 == MAX_ITER);
                    int isInside2 = (iter2 == MAX_ITER);
                    
                    pixels[py * SCREEN_WIDTH + (px + i)] = (Color){
                        (byte)(brightness1 * (1 - isInside1)),
                        (byte)(((brightness1 * 2) % 255) * (1 - isInside1)),
                        (byte)(((brightness1 * 16) % 255) * (1 - isInside1)),
                        255
                    };
                    pixels[(py + 1) * SCREEN_WIDTH + (px + i)] = (Color){
                        (byte)(brightness2 * (1 - isInside2)),
                        (byte)(((brightness2 * 2) % 255) * (1 - isInside2)),
                        (byte)(((brightness2 * 16) % 255) * (1 - isInside2)),
                        255
                    };
                }
            }
        }
        
        UpdateTexture(mandelbrotTexture, pixels);
        
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(mandelbrotTexture, 0, 0, WHITE);
        DrawText(TextFormat("FPS: %d", GetFPS()), 10, 10, 20, GREEN);
        EndDrawing();
    }
    
    UnloadTexture(mandelbrotTexture);
    free(iters1);
    free(iters2);
    free(pixels);
    CloseWindow();
    
    return 0;
}