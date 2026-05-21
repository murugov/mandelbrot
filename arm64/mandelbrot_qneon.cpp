#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <arm_neon.h>

typedef unsigned char byte;

#define ANSI_COLOR_RED   "\x1b[31m"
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


static inline void mandelbrot_qneon(xmm_t* xmm0, xmm_t* xmm1, xmm_t* xmm2, xmm_t* xmm3)
{
    float32x4_t cx0 = vld1q_f32(xmm0->cx_arr);
    float32x4_t cx1 = vld1q_f32(xmm1->cx_arr);
    float32x4_t cx2 = vld1q_f32(xmm2->cx_arr);
    float32x4_t cx3 = vld1q_f32(xmm3->cx_arr);

    float32x4_t cy0 = vld1q_f32(xmm0->cy_arr);
    float32x4_t cy1 = vld1q_f32(xmm1->cy_arr);
    float32x4_t cy2 = vld1q_f32(xmm2->cy_arr);
    float32x4_t cy3 = vld1q_f32(xmm3->cy_arr);
    
    float32x4_t zx0 = vdupq_n_f32(0.0f);
    float32x4_t zx1 = vdupq_n_f32(0.0f);
    float32x4_t zx2 = vdupq_n_f32(0.0f);
    float32x4_t zx3 = vdupq_n_f32(0.0f);

    float32x4_t zy0 = vdupq_n_f32(0.0f);
    float32x4_t zy1 = vdupq_n_f32(0.0f);
    float32x4_t zy2 = vdupq_n_f32(0.0f);
    float32x4_t zy3 = vdupq_n_f32(0.0f);
    
    int32x4_t iters0 = vdupq_n_s32(MAX_ITER);
    int32x4_t iters1 = vdupq_n_s32(MAX_ITER);
    int32x4_t iters2 = vdupq_n_s32(MAX_ITER);
    int32x4_t iters3 = vdupq_n_s32(MAX_ITER);
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        float32x4_t zx0_2 = vmulq_f32(zx0, zx0);
        float32x4_t zx1_2 = vmulq_f32(zx1, zx1);
        float32x4_t zx2_2 = vmulq_f32(zx2, zx2);
        float32x4_t zx3_2 = vmulq_f32(zx3, zx3);

        float32x4_t zy0_2 = vmulq_f32(zy0, zy0);
        float32x4_t zy1_2 = vmulq_f32(zy1, zy1);
        float32x4_t zy2_2 = vmulq_f32(zy2, zy2);
        float32x4_t zy3_2 = vmulq_f32(zy3, zy3);
        
        float32x4_t z0_2 = vaddq_f32(zx0_2, zy0_2);
        float32x4_t z1_2 = vaddq_f32(zx1_2, zy1_2);
        float32x4_t z2_2 = vaddq_f32(zx2_2, zy2_2);
        float32x4_t z3_2 = vaddq_f32(zx3_2, zy3_2);

        uint32x4_t mask0 = vcgtq_f32(z0_2, vdupq_n_f32(4.0f));
        uint32x4_t mask1 = vcgtq_f32(z1_2, vdupq_n_f32(4.0f));
        uint32x4_t mask2 = vcgtq_f32(z2_2, vdupq_n_f32(4.0f));
        uint32x4_t mask3 = vcgtq_f32(z3_2, vdupq_n_f32(4.0f));
        
        int32x4_t current_iter = vdupq_n_s32(iter);
        
        uint32x4_t need_update0 = vandq_u32(mask0, vceqq_s32(iters0, vdupq_n_s32(MAX_ITER)));
        uint32x4_t need_update1 = vandq_u32(mask1, vceqq_s32(iters1, vdupq_n_s32(MAX_ITER)));
        uint32x4_t need_update2 = vandq_u32(mask2, vceqq_s32(iters2, vdupq_n_s32(MAX_ITER)));
        uint32x4_t need_update3 = vandq_u32(mask3, vceqq_s32(iters3, vdupq_n_s32(MAX_ITER)));
        
        iters0 = vbslq_s32(need_update0, current_iter, iters0);
        iters1 = vbslq_s32(need_update1, current_iter, iters1);
        iters2 = vbslq_s32(need_update2, current_iter, iters2);
        iters3 = vbslq_s32(need_update3, current_iter, iters3);
        
        uint32x4_t still_active0 = vceqq_s32(iters0, vdupq_n_s32(MAX_ITER));
        uint32x4_t still_active1 = vceqq_s32(iters1, vdupq_n_s32(MAX_ITER));
        uint32x4_t still_active2 = vceqq_s32(iters2, vdupq_n_s32(MAX_ITER));
        uint32x4_t still_active3 = vceqq_s32(iters3, vdupq_n_s32(MAX_ITER));
        
        if (vaddvq_u32(still_active0) == 0 && vaddvq_u32(still_active1) == 0
        && vaddvq_u32(still_active2) == 0 && vaddvq_u32(still_active3) == 0) break;
        
        float32x4_t zxzy0 = vmulq_f32(zx0, zy0);
        float32x4_t zxzy1 = vmulq_f32(zx1, zy1);
        float32x4_t zxzy2 = vmulq_f32(zx2, zy2);
        float32x4_t zxzy3 = vmulq_f32(zx3, zy3);
        
        zx0 = vaddq_f32(vsubq_f32(zx0_2, zy0_2), cx0);
        zx1 = vaddq_f32(vsubq_f32(zx1_2, zy1_2), cx1);
        zx2 = vaddq_f32(vsubq_f32(zx2_2, zy2_2), cx2);
        zx3 = vaddq_f32(vsubq_f32(zx3_2, zy3_2), cx3);

        zy0 = vaddq_f32(vmulq_n_f32(zxzy0, 2.0f), cy0);
        zy1 = vaddq_f32(vmulq_n_f32(zxzy1, 2.0f), cy1);
        zy2 = vaddq_f32(vmulq_n_f32(zxzy2, 2.0f), cy2);
        zy3 = vaddq_f32(vmulq_n_f32(zxzy3, 2.0f), cy3);
    }
    
    vst1q_s32(xmm0->iters, iters0);
    vst1q_s32(xmm1->iters, iters1);
    vst1q_s32(xmm2->iters, iters2);
    vst1q_s32(xmm3->iters, iters3);
}


int main(void)
{
    float offsetX = -2.0f;
    float offsetY = -1.2f;
    float scale = 3.0f / SCREEN_WIDTH;
    
    SetTraceLogLevel(LOG_NONE);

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
    
    int* iters0 = (int*)calloc(4, sizeof(int));
    int* iters1 = (int*)calloc(4, sizeof(int));
    int* iters2 = (int*)calloc(4, sizeof(int));
    int* iters3 = (int*)calloc(4, sizeof(int));
    if (iters0 == NULL || iters1 == NULL || iters2 == NULL || iters3 == NULL)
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
            for (int px = 0; px < SCREEN_WIDTH; px += 16)
            {
                float __attribute__((aligned(16))) cx_arr0[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cx_arr1[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cx_arr2[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cx_arr3[4] = {0.0f, 0.0f, 0.0f, 0.0f};

                float __attribute__((aligned(16))) cy_arr0[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cy_arr1[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cy_arr2[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                float __attribute__((aligned(16))) cy_arr3[4] = {0.0f, 0.0f, 0.0f, 0.0f};

                for (int i = 0; i < 4; i++)
                {
                    float tmp = offsetX + (px + i) * scale;
                    cx_arr0[i] = tmp;
                    cx_arr1[i] = tmp + (scale * 4);
                    cx_arr2[i] = tmp + (scale * 8);
                    cx_arr3[i] = tmp + (scale * 12);

                    tmp = offsetY + py * scale;
                    cy_arr0[i] = tmp;
                    cy_arr1[i] = tmp;
                    cy_arr2[i] = tmp;
                    cy_arr3[i] = tmp;
                }

                xmm_t xmm0 = {cx_arr0, cy_arr0, iters0};
                xmm_t xmm1 = {cx_arr1, cy_arr1, iters1};
                xmm_t xmm2 = {cx_arr2, cy_arr2, iters2};
                xmm_t xmm3 = {cx_arr3, cy_arr3, iters3};

                mandelbrot_qneon(&xmm0, &xmm1, &xmm2, &xmm3);

                if (xmm0.iters == NULL || xmm1.iters == NULL || xmm2.iters == NULL || xmm3.iters == NULL)
                {
                    free(pixels);
                    CloseWindow();
                    return -2;
                }

                for (int i = 0; i < 4; i++)
                {
                    int iter0 = xmm0.iters[i];
                    int iter1 = xmm1.iters[i];
                    int iter2 = xmm2.iters[i];
                    int iter3 = xmm3.iters[i];
                    
                    int brightness0 = (iter0 * 255) / MAX_ITER;
                    int brightness1 = (iter1 * 255) / MAX_ITER;
                    int brightness2 = (iter2 * 255) / MAX_ITER;
                    int brightness3 = (iter3 * 255) / MAX_ITER;

                    int isInside0 = (iter0 == MAX_ITER);
                    int isInside1 = (iter1 == MAX_ITER);
                    int isInside2 = (iter2 == MAX_ITER);
                    int isInside3 = (iter3 == MAX_ITER);
                    
                    int tmp = py * SCREEN_WIDTH + (px + i);

                    pixels[tmp] = (Color){
                        (byte)(brightness0 * (1 - isInside0)),
                        (byte)(((brightness0 * 2) % 255) * (1 - isInside0)),
                        (byte)(((brightness0 * 16) % 255) * (1 - isInside0)),
                        255
                    };
                    pixels[tmp + 4] = (Color){
                        (byte)(brightness1 * (1 - isInside1)),
                        (byte)(((brightness1 * 2) % 255) * (1 - isInside1)),
                        (byte)(((brightness1 * 16) % 255) * (1 - isInside1)),
                        255
                    };
                    pixels[tmp + 8] = (Color){
                        (byte)(brightness2 * (1 - isInside2)),
                        (byte)(((brightness2 * 2) % 255) * (1 - isInside2)),
                        (byte)(((brightness2 * 16) % 255) * (1 - isInside2)),
                        255
                    };
                    pixels[tmp + 12] = (Color){
                        (byte)(brightness3 * (1 - isInside3)),
                        (byte)(((brightness3 * 2) % 255) * (1 - isInside3)),
                        (byte)(((brightness3 * 16) % 255) * (1 - isInside3)),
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
    free(iters0);
    free(iters1);
    free(iters2);
    free(iters3);
    free(pixels);
    CloseWindow();
    
    return 0;
}