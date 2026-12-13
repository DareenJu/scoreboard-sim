/* isa.h - instruction set: opcodes and field decoding.
 * Format (32 bit): [31:28]=0 | [27:24] OPCODE | [23:20] DST | [19:16] SRC0 | [15:12] SRC1 | [11:0] IMM
 */
#ifndef ISA_H
#define ISA_H
#include <stdint.h>

typedef enum { OP_LD = 0, OP_ST = 1, OP_ADD = 2, OP_SUB = 3, OP_MULT = 4, OP_DIV = 5, OP_HALT = 6 } Opcode;

#define INST_OPCODE(w) (((w) >> 24) & 0xF)
#define INST_DST(w)    (((w) >> 20) & 0xF)
#define INST_SRC0(w)   (((w) >> 16) & 0xF)
#define INST_SRC1(w)   (((w) >> 12) & 0xF)
#define INST_IMM(w)    ((w) & 0xFFF)

#endif
