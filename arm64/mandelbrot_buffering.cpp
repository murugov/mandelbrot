#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef unsigned char byte;

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_RESET "\x1b[0m"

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
        return -1;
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
        
        UpdateTexture(mandelbrotTexture, pixels);
        
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(mandelbrotTexture, 0, 0, WHITE);
        DrawText(TextFormat("FPS: %d", GetFPS()), 10, 10, 20, GREEN);
        EndDrawing();
    }
    
    UnloadTexture(mandelbrotTexture);
    free(iters);
    free(pixels);
    CloseWindow();
    
    return 0;
}