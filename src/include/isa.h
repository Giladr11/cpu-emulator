#pragma once

#include "system.h"


/* Opcodes defenitions */
typedef enum {
    OP_LOAD = 0x01,
    OP_STORE = 0x02,
    OP_ADD = 0x03,
    OP_SUB = 0x04,
    OP_MUL = 0x05,
    OP_DIV = 0x06,
    OP_XOR = 0x07,
    OP_OR = 0x08,
    OP_AND = 0x09,
    OP_SHR = 0x0A,
    OP_SHL = 0x0B,
    OP_JZ = 0x0C,
    OP_JNZ = 0x0D,
    OP_JMP = 0x0E,
    OP_CMP = 0x0F,
    OP_PUSH = 0x10,
    OP_POP = 0x11,
    OP_HLT = 0x12,
    OP_MOV = 0x13,
    OP_NOP = 0x90,
} opcode_t;


/* Opcode Logic declarations */
// void op_load(system_t* system, opcode_t opcode);
// void op_store(system_t* system, opcode_t opcode);
// void op_add(system_t* system, opcode_t opcode);
// void op_sub(system_t* system, opcode_t opcode);
// void op_mul(system_t* system, opcode_t opcode);
// void op_div(system_t* system, opcode_t opcode);
// void op_xor(system_t* system, opcode_t opcode);
// void op_or(system_t* system, opcode_t opcode);
// void op_and(system_t* system, opcode_t opcode);
// void op_shr(system_t* system, opcode_t opcode);
// void op_shl(system_t* system, opcode_t opcode);
// void op_jz(system_t* system, opcode_t opcode);
// void op_jnz(system_t* system, opcode_t opcode);
// void op_jmp(system_t* system, opcode_t opcode);
// void op_cmp(system_t* system, opcode_t opcode);
// void op_push(system_t* system, opcode_t opcode);
// void op_pop(system_t* system, opcode_t opcode);
// void op_hlt(system_t* system, opcode_t opcode);
// void op_mov(system_t* system, opcode_t opcode);
// void op_nop(system_t* system, opcode_t opcode);


/* Opcodes handler type */
typedef void (*opcode_handler_t)(system_t*, opcode_t);

/* Opcodes handler declaration */
extern const opcode_handler_t opcode_handlers[256];
