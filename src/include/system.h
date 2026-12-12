#pragma once

#define MEMORY_SIZE (1ULL << 32) // 4 GiB (32bit arch).

#include "cpu.h"


typedef struct {
    cpu_t* cpu;                      
    uint8_t ram[MEMORY_SIZE];
} system_t;