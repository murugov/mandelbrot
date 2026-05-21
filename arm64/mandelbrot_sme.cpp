#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <arm_sme.h>

typedef unsigned char byte;

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_RESET "\x1b[0m"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define MAX_ITER 256
#define SVL 16

__arm_locally_streaming
static void mandelbrot_sme(float* cx_arr, float cy, int* iter_counts, int count)
{    
    svbool_t pg = svwhilelt_b32(0, count);
    svfloat32_t cx = svld1_f32(pg, cx_arr);
    svfloat32_t cy_vec = svdup_f32(cy);
    
    svfloat32_t zx = svdup_f32(0.0f);
    svfloat32_t zy = svdup_f32(0.0f);
    svint32_t iter_count = svdup_s32(MAX_ITER);
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        svfloat32_t zx2 = svmul_f32_z(pg, zx, zx);
        svfloat32_t zy2 = svmul_f32_z(pg, zy, zy);
        svfloat32_t z2 = svadd_f32_z(pg, zx2, zy2);
        
        svbool_t escaped = svcmpgt_f32(pg, z2, svdup_f32(4.0f));
        
        svint32_t current_iter = svdup_s32(iter);
        svbool_t need_update = svand_b_z(pg, escaped, svcmpeq_s32(pg, iter_count, svdup_s32(MAX_ITER)));
        iter_count = svsel_s32(need_update, current_iter, iter_count);
        
        if (!svptest_any(pg, svcmpeq_s32(pg, iter_count, svdup_s32(MAX_ITER)))) break;
        
        svfloat32_t zxzy = svmul_f32_z(pg, zx, zy);
        zx = svadd_f32_z(pg, svsub_f32_z(pg, zx2, zy2), cx);
        zy = svadd_f32_z(pg, svmul_f32_z(pg, zxzy, svdup_f32(2.0f)), cy_vec);
    }
    
    svst1_s32(pg, iter_counts, iter_count);
}


int main(void)
{
    float offsetX = -2.0f;
    float offsetY = -1.2f;
    float scale = 3.0f / SCREEN_WIDTH;
    
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Mandelbrot");
    
    Color* pixels = (Color*)calloc(SCREEN_WIDTH * SCREEN_HEIGHT, sizeof(Color));
    if (!pixels)
    {
        printf(ANSI_COLOR_RED "Failed to allocate memory for pixels!\n" ANSI_COLOR_RESET);
        CloseWindow();
        return -1;
    }
    
    float* cx_buffer = (float*)aligned_alloc(64, SCREEN_WIDTH * sizeof(float));
    int* iter_buffer = (int*)aligned_alloc(64, 64 * sizeof(int));
    
    if (cx_buffer == NULL || iter_buffer == NULL)
    {
        printf(ANSI_COLOR_RED "Failed to allocate memory for iter_buffer!\n" ANSI_COLOR_RESET);
        free(pixels);
        CloseWindow();
        return -1;
    }
    
    Image placeholder = GenImageColor(SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
    Texture2D mandelbrotTexture = LoadTextureFromImage(placeholder);
    UnloadImage(placeholder);
        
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
        
        for (int py = 0; py < SCREEN_HEIGHT; py++)
        {
            float cy = offsetY + py * scale;
            
            for (int px = 0; px < SCREEN_WIDTH; px += svl)
            {
                int batch_size = (px + svl <= SCREEN_WIDTH) ? svl : SCREEN_WIDTH - px;
                
                for (int i = 0; i < batch_size; i++)
                    cx_buffer[i] = offsetX + (px + i) * scale;
                
                mandelbrot_sme(cx_buffer, cy, iter_buffer, batch_size);
                
                for (int i = 0; i < batch_size; i++)
                {
                    int iter = iter_buffer[i];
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
        
        UpdateTexture(mandelbrotTexture, pixels);
        
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(mandelbrotTexture, 0, 0, WHITE);
        DrawText(TextFormat("FPS: %d (SME on M4)", GetFPS()), 10, 10, 20, GREEN);
        EndDrawing();
    }
    
    UnloadTexture(mandelbrotTexture);
    free(cx_buffer);
    free(iter_buffer);
    free(pixels);
    CloseWindow();
    
    return 0;
}