#include <stdio.h>

int main() {
    __builtin_cpu_init(); // Обязательно инициализировать перед проверкой

    if (__builtin_cpu_supports("avx512f")) printf("Доступны 512-битные ZMM\n");
    else if (__builtin_cpu_supports("avx2")) printf("Доступны 256-битные YMM\n");
    else if (__builtin_cpu_supports("sse2")) printf("Доступны 128-битные XMM\n");
    
    return 0;
}