#pragma once

#include <stdint.h>

#define GENERAL_PURPOSE_REGS_COUNT 16 // 16 general purpose ARM registers.


/*
 * R0  - Return value.
 * R13 - Stack pointer.
 * R14 - Return Address (Link register).
 * R15 - Program counter.
*/
typedef enum {
    REG_R0 = 0, 
    REG_R1,     
    REG_R2,
    REG_R3,
    REG_R4,
    REG_R5,
    REG_R6,
    REG_R7, 
    REG_R8,
    REG_R9,
    REG_R10,
    REG_R11,
    REG_R12,
    REG_SP,    
    REG_LR,    
    REG_PC     
} register_id_t;


typedef uint32_t register_file_t[GENERAL_PURPOSE_REGS_COUNT];