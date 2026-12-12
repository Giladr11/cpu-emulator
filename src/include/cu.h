#pragma once

#include "system.h"
#include "isa.h"

typedef struct {     
   uint8_t condition;            // Bits 31-28 (4 bits).
   uint8_t instruction_type;     // Bits 26-27 (2 bits).
   uint8_t immediate;            // Bit  25.
   uint8_t opcode;               // Bits 21-24 (4 bit).
   uint8_t set_condition_code;   // Bit  20.
   uint8_t rn;                   // Bits 16-19 (4 bits) src operand.
   uint8_t rd;                   // Bits 12-15 (4 bits) dst operand.
   uint16_t operand2;            // Bits 0-11 (12 bits) second operand.
} arm_instruction_t;


/* 
 * One instruction cycle.
 * (Fetch -> Decode -> Execute)
*/
void instruction_cycle(system_t* system);
