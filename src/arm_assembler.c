#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES 1024
#define MAX_LABELS 256
#define LINE_SIZE 256

typedef struct {
    char name[64];
    uint32_t address;
} Label;

typedef struct {
    char text[LINE_SIZE];
    unsigned source_line;
    uint32_t address;
} SourceLine;

static SourceLine lines[MAX_LINES];
static Label labels[MAX_LABELS];
static int line_count, label_count;

static char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) *--end = '\0';
    return s;
}

static void remove_comment(char *s) {
    while (*s) {
        if (*s == ';' || *s == '@') {
            *s = '\0';
            return;
        }
        s++;
    }
}

static int register_number(const char *s) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%s", s);
    char *p = trim(buf);
    if (!strcmp(p, "SP") || !strcmp(p, "sp")) return 13;
    if (!strcmp(p, "LR") || !strcmp(p, "lr")) return 14;
    if (!strcmp(p, "PC") || !strcmp(p, "pc")) return 15;
    if (toupper((unsigned char)p[0]) != 'R') return -1;
    char *end;
    long n = strtol(p + 1, &end, 10);
    return (*end == '\0' && n >= 0 && n <= 15) ? (int)n : -1;
}

static int immediate(const char *s, long *value) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%s", s);
    char *p = trim(buf);
    if (*p == '#') p++;
    char *end;
    long n = strtol(p, &end, 0);
    while (isspace((unsigned char)*end)) end++;
    if (p == end || *end) return 0;
    *value = n;
    return 1;
}

static int find_label(const char *name, uint32_t *address) {
    for (int i = 0; i < label_count; i++) {
        if (!strcmp(labels[i].name, name)) {
            *address = labels[i].address;
            return 1;
        }
    }
    return 0;
}

/* ARM data-processing immediate: 8-bit value rotated right by an even amount. */
static int encode_immediate(uint32_t value, uint32_t *field) {
    for (unsigned rotate = 0; rotate < 16; rotate++) {
        unsigned shift = rotate * 2;
        uint32_t rotated = shift
            ? (value << shift) | (value >> (32 - shift))
            : value;
        if ((rotated & 0xffffff00u) == 0) {
            *field = (rotate << 8) | (rotated & 0xffu);
            return 1;
        }
    }
    return 0;
}

/* Split up to three comma-separated operands. */
static int operands(char *s, char out[][64], int max) {
    int count = 0;
    char *p = s;
    while (*p) {
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;
        if (count == max) return -1;
        char *start = p;
        while (*p && *p != ',') p++;
        size_t n = (size_t)(p - start);
        if (n >= 64) return -1;
        memcpy(out[count], start, n);
        out[count][n] = '\0';
        strcpy(out[count], trim(out[count]));
        count++;
        if (*p == ',') p++;
    }
    return count;
}

static int encode_dp(const char *mnemonic, char op[][64], int n,
                     uint32_t *word, char *error, size_t error_size) {
    int opcode, rn = 0, rd, operand_index;
    int needs_rn = 1;

    if (!strcmp(mnemonic, "MOV")) { opcode = 13; needs_rn = 0; }
    else if (!strcmp(mnemonic, "ADD")) opcode = 4;
    else if (!strcmp(mnemonic, "SUB")) opcode = 2;
    else if (!strcmp(mnemonic, "AND")) opcode = 0;
    else if (!strcmp(mnemonic, "ORR")) opcode = 12;
    else if (!strcmp(mnemonic, "EOR")) opcode = 1;
    else if (!strcmp(mnemonic, "CMP")) { opcode = 10; needs_rn = 0; }
    else return 0;

    if ((!strcmp(mnemonic, "CMP") && n != 2) ||
        (!strcmp(mnemonic, "MOV") && n != 2) ||
        (needs_rn && n != 3)) {
        snprintf(error, error_size, "wrong number of operands for %s", mnemonic);
        return -1;
    }

    if (!strcmp(mnemonic, "CMP")) {
        rn = register_number(op[0]);
        rd = 0;
        operand_index = 1;
    } else {
        rd = register_number(op[0]);
        if (needs_rn) rn = register_number(op[1]);
        operand_index = needs_rn ? 2 : 1;
    }
    if (rd < 0 || rn < 0) {
        snprintf(error, error_size, "invalid register");
        return -1;
    }

    uint32_t op2, immediate_bit = 0;
    long imm;
    if (immediate(op[operand_index], &imm)) {
        if (imm < 0 || (unsigned long)imm > 0xfffffffful ||
            !encode_immediate((uint32_t)imm, &op2)) {
            snprintf(error, error_size, "immediate cannot be encoded in A32");
            return -1;
        }
        immediate_bit = 1;
    } else {
        int rm = register_number(op[operand_index]);
        if (rm < 0) {
            snprintf(error, error_size, "invalid operand2");
            return -1;
        }
        op2 = (uint32_t)rm;
    }

    /* AL condition, immediate bit, opcode, S bit for CMP, Rn, Rd, Operand2. */
    *word = 0xE0000000u | (immediate_bit << 25) |
            ((uint32_t)opcode << 21) |
            ((uint32_t)(!strcmp(mnemonic, "CMP")) << 20) |
            ((uint32_t)rn << 16) | ((uint32_t)rd << 12) | op2;
    return 1;
}

static int encode_memory(const char *mnemonic, char op[][64], int n,
                         uint32_t *word, char *error, size_t error_size) {
    int load = !strcmp(mnemonic, "LDR");
    if (!load && strcmp(mnemonic, "STR")) return 0;
    if (n != 2) {
        snprintf(error, error_size, "LDR/STR syntax: %s Rd, [Rn, #offset]", mnemonic);
        return -1;
    }

    int rd = register_number(op[0]);
    char mem[64];
    snprintf(mem, sizeof mem, "%s", op[1]);
    char *p = trim(mem);
    if (rd < 0 || *p != '[') {
        snprintf(error, error_size, "invalid LDR/STR operand");
        return -1;
    }
    char *close = strchr(p, ']');
    if (!close) {
        snprintf(error, error_size, "missing ] in memory operand");
        return -1;
    }
    *close = '\0';
    char inside[64];
    snprintf(inside, sizeof inside, "%s", p + 1);
    char parts[2][64] = {{0}};
    int count = operands(inside, parts, 2);
    if (count < 1 || count > 2) {
        snprintf(error, error_size, "invalid memory operand");
        return -1;
    }

    int rn = register_number(parts[0]);
    if (rn < 0) {
        snprintf(error, error_size, "invalid base register");
        return -1;
    }
    long offset = 0;
    int up = 1;
    if (count == 2) {
        char *off = trim(parts[1]);
        if (*off == '-') { up = 0; off++; }
        if (!immediate(off, &offset) || offset < 0 || offset > 4095) {
            snprintf(error, error_size, "offset must be an immediate from 0 to 4095");
            return -1;
        }
    }
    int writeback = (close[1] == '!');
    *word = 0xE4000000u | (1u << 26) | (1u << 24) |
            ((uint32_t)up << 23) | ((uint32_t)writeback << 21) |
            ((uint32_t)load << 20) | ((uint32_t)rn << 16) |
            ((uint32_t)rd << 12) | (uint32_t)offset;
    return 1;
}

static int encode_line(SourceLine *line, uint32_t *word,
                       char *error, size_t error_size) {
    char copy[LINE_SIZE];
    memcpy(copy, line->text, sizeof copy);
    copy[sizeof copy - 1] = '\0';
    char *s = trim(copy);
    char mnemonic[16] = {0};
    int i = 0;
    while (*s && !isspace((unsigned char)*s) && i < 15)
        mnemonic[i++] = (char)toupper((unsigned char)*s++);
    while (isspace((unsigned char)*s)) s++;

    char op[3][64] = {{0}};
    int n = operands(s, op, 3);
    if (n < 0) {
        snprintf(error, error_size, "too many or oversized operands");
        return 0;
    }

    if (!strcmp(mnemonic, "NOP")) {
        if (n) { snprintf(error, error_size, "NOP takes no operands"); return 0; }
        *word = 0xE1A00000u; /* MOV R0, R0 */
        return 1;
    }

    if (!strcmp(mnemonic, "B") || !strcmp(mnemonic, "BL") ||
        !strcmp(mnemonic, "BEQ") || !strcmp(mnemonic, "BNE")) {
        if (n != 1) {
            snprintf(error, error_size, "branch syntax: B/BL/BEQ/BNE label");
            return 0;
        }
        uint32_t target;
        if (!find_label(op[0], &target)) {
            snprintf(error, error_size, "unknown branch label: %s", op[0]);
            return 0;
        }
        int64_t delta = (int64_t)target - ((int64_t)line->address + 8);
        if ((delta & 3) || delta < -33554432LL || delta > 33554428LL) {
            snprintf(error, error_size, "branch target out of range or unaligned");
            return 0;
        }
        uint32_t cond = !strcmp(mnemonic, "BEQ") ? 0u :
                        !strcmp(mnemonic, "BNE") ? 1u : 14u;
        uint32_t link = !strcmp(mnemonic, "BL");
        *word = (cond << 28) | (5u << 25) | (link << 24) |
                ((uint32_t)(delta >> 2) & 0x00ffffffu);
        return 1;
    }

    int result = encode_dp(mnemonic, op, n, word, error, error_size);
    if (result) return result > 0;
    result = encode_memory(mnemonic, op, n, word, error, error_size);
    if (result) return result > 0;

    snprintf(error, error_size, "unsupported instruction: %s", mnemonic);
    return 0;
}

static int first_pass(const char *input) {
    FILE *f = fopen(input, "r");
    if (!f) { perror(input); return 0; }

    char buffer[LINE_SIZE];
    uint32_t address = 0;
    unsigned source_line = 0;
    line_count = label_count = 0;

    while (fgets(buffer, sizeof buffer, f)) {
        source_line++;
        remove_comment(buffer);
        char *s = trim(buffer);
        if (!*s) continue;

        char *colon = strchr(s, ':');
        if (colon) {
            *colon = '\0';
            char *name = trim(s);
            if (!*name || label_count >= MAX_LABELS) {
                fprintf(stderr, "%s:%u: invalid/too many labels\n", input, source_line);
                fclose(f); return 0;
            }
            for (int j = 0; j < label_count; j++) {
                if (!strcmp(labels[j].name, name)) {
                    fprintf(stderr, "%s:%u: duplicate label %s\n", input, source_line, name);
                    fclose(f); return 0;
                }
            }
            snprintf(labels[label_count].name, sizeof labels[label_count].name, "%s", name);
            labels[label_count++].address = address;
            s = trim(colon + 1);
            if (!*s) continue;
        }

        if (line_count >= MAX_LINES) {
            fprintf(stderr, "%s: too many instructions\n", input);
            fclose(f); return 0;
        }
        snprintf(lines[line_count].text, sizeof lines[line_count].text, "%s", s);
        lines[line_count].source_line = source_line;
        lines[line_count].address = address;
        line_count++;
        address += 4; /* A32 instructions are always 4 bytes. */
    }
    fclose(f);
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s input.s output.bin\n", argv[0]);
        return 1;
    }
    if (!first_pass(argv[1])) return 1;

    uint32_t *words = calloc((size_t)line_count, sizeof *words);
    if (!words) { perror("calloc"); return 1; }

    for (int i = 0; i < line_count; i++) {
        char error[160] = {0};
        if (!encode_line(&lines[i], &words[i], error, sizeof error)) {
            fprintf(stderr, "%s:%u: %s\n", argv[1], lines[i].source_line, error);
            free(words);
            return 1;
        }
        printf("%08X: %08X\n", lines[i].address, words[i]);
    }

    FILE *out = fopen(argv[2], "wb");
    if (!out) { perror(argv[2]); free(words); return 1; }
    for (int i = 0; i < line_count; i++) {
        unsigned char b[4] = {
            (unsigned char)words[i],
            (unsigned char)(words[i] >> 8),
            (unsigned char)(words[i] >> 16),
            (unsigned char)(words[i] >> 24)
        };
        if (fwrite(b, 1, 4, out) != 4) {
            perror("fwrite"); fclose(out); free(words); return 1;
        }
    }
    if (fclose(out) != 0) { perror("fclose"); free(words); return 1; }

    printf("Wrote %d ARM32 instructions to %s\n", line_count, argv[2]);
    free(words);
    return 0;
}
