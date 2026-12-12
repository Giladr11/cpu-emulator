/*
    Purpose: CPU's Control Unit, manages cpu flow.
*/

#include "../include/isa.h"
#include "../include/cu.h"

/* Opcodes handler */
// const opcode_handler_t opcode_handlers[256] = {
//     [OP_LOAD]  = op_load,
//     [OP_STORE] = op_store,
//     [OP_ADD]   = op_add,
//     [OP_SUB]   = op_sub,
//     [OP_MUL]   = op_mul,
//     [OP_DIV]   = op_div,
//     [OP_XOR]   = op_xor,
//     [OP_OR]    = op_or,
//     [OP_AND]   = op_and,
//     [OP_SHR]   = op_shr,
//     [OP_SHL]   = op_shl,
//     [OP_JZ]    = op_jz,
//     [OP_JNZ]   = op_jnz,
//     [OP_JMP]   = op_jmp,
//     [OP_CMP]   = op_cmp,
//     [OP_PUSH]  = op_push,
//     [OP_POP]   = op_pop,
//     [OP_HLT]   = op_hlt,
//     [OP_MOV]   = op_mov,
//     [OP_NOP]   = op_nop,
// };

/*
 * Fetch phase.
 * Extracts one 4 byte little endian instruction from system ram,
 * then forwards it to the decode phase.
*/
uint32_t fetch_instruction(system_t* system)
{
    if (system->cpu->registers[REG_PC] > (RAM_SIZE - 4))
    {
        system->cpu->halted = true;
        return 0;
    }
    
    uint32_t ram_instruction = 
        (uint32_t)system->ram[system->cpu->registers[REG_PC]++] |
        ((uint32_t)system->ram[system->cpu->registers[REG_PC]++] << 8) |
        ((uint32_t)system->ram[system->cpu->registers[REG_PC]++] << 16) |
        ((uint32_t)system->ram[system->cpu->registers[REG_PC]++] << 24);
    
    return ram_instruction;
}

/*
 * Decode phase.
 * Disassembles a 4 byte ram fetched instruction into an instruction struct.
*/
arm_instruction_t decode_instruction(uint32_t ram_instruction)
{
    arm_instruction_t decoded_instruction = {0};

    decoded_instruction.condition = (ram_instruction >> 28) & 0xF;
    decoded_instruction.instruction_type = (ram_instruction >> 26) & 0x3;
    decoded_instruction.immediate = (ram_instruction >> 25) & 0x1;
    decoded_instruction.opcode = (ram_instruction >> 21) & 0xF;
    decoded_instruction.set_condition_code = (ram_instruction >> 20) & 0x1;
    decoded_instruction.rn = (ram_instruction >> 16) & 0xF;
    decoded_instruction.rd = (ram_instruction >> 12) & 0xF;
    decoded_instruction.operand2 = ram_instruction & 0xFFF;

    return decoded_instruction;
}

/*
 * Execute phase
 * Recieves a decoded ram fetched instruction
*/
void execute_instruction(system_t* system, arm_instruction_t decoded_instruction)
{

}

/* One instruction step.
   (Fetch -> Decode -> Execute)
*/
void instruction_cycle(system_t* system)
{
     
}