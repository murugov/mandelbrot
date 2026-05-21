#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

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
        
        if (x2 + y2 > 10.0f)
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
    
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Mandelbrot");
    
    Color* pixels = (Color*)calloc(SCREEN_WIDTH * SCREEN_HEIGHT, sizeof(Color));
    if (pixels == NULL)
    {
        printf("Failed to allocate memory for pixels!\n");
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
        
        if (IsKeyDown(KEY_MINUS))
        {
            float centerX = offsetX + (SCREEN_WIDTH / 2) * scale;
            float centerY = offsetY + (SCREEN_HEIGHT / 2) * scale;
            scale /= 0.95f;
            offsetX = centerX - (SCREEN_WIDTH / 2) * scale;
            offsetY = centerY - (SCREEN_HEIGHT / 2) * scale;
        }
        
        for (int py = 0; py < SCREEN_HEIGHT; py++)
        {
            for (int px = 0; px < SCREEN_WIDTH; px++)
            {
                float cx = offsetX + px * scale;
                float cy = offsetY + py * scale;
                
                int iter = mandelbrot(cx, cy);
                
                int brightness = (iter * 255) / MAX_ITER;
                int isInside = (iter == MAX_ITER);

                pixels[py * SCREEN_WIDTH + px] = (Color){
                    (byte)(brightness * (1 - isInside)),
                    (byte)(((brightness * 2) % 255) * (1 - isInside)),
                    (byte)(((brightness * 16) % 255) * (1 - isInside)),
                    255
                };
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
    free(pixels);
    CloseWindow();
    
    return 0;
}