#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "register_file.h"


typedef struct {
    uint32_t ir;                 // Instruction register (holds the fetched instruction from memory).
    uint32_t cpsr;               // current program status register (flags..).
    register_file_t registers;   // register file.
    uint64_t cycles;             // total cycles count.
    bool halted;                 // Is cpu halted.
} cpu_t;
