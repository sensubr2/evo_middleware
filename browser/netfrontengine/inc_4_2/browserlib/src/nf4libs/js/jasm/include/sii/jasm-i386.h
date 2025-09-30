/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/*
 * Rapid prototyping for Warp assembler library (IA32 special header file).
 */

#ifndef JASMI386_H
#define JASMI386_H

/* IA32 (x86) special: Basic native instructions, etc. */
/* IA32 Registers*/
#define REG_EAX 0
#define REG_ECX 1
#define REG_EDX 2
#define REG_EBX 3
#define REG_ESP 4
#define REG_EBP 5
#define REG_ESI 6
#define REG_EDI 7

/* IA32 Addressing Mode Byte */
/* Mod field in Addressing Mode Byte (32 bit mode) */
#define MF_MOD0 0x0  /* 00(...)... */
#define MF_MOD1 0x40 /* 01(...)... */
#define MF_MOD2 0x80 /* 10(...)... */
#define MF_MOD3 0xc0 /* 11(...)... */
/* Register field in Addressing Mode Byte (32 bit mode) */
#define RF_EAX 0x0  /* ..(000)... */
#define RF_ECX 0x08 /* ..(001)... */
#define RF_EDX 0x10 /* ..(010)... */
#define RF_EBX 0x18 /* ..(011)... */
#define RF_ESP 0x20 /* ..(100)... */
#define RF_EBP 0x28 /* ..(101)... */
#define RF_ESI 0x30 /* ..(110)... */
#define RF_EDI 0x38 /* ..(111)... */
/* index field in Addressing Mode Byte (32 bit mode) */
#define IDX_000 0x0  /* ..(000)... */
#define IDX_001 0x08 /* ..(001)... */
#define IDX_010 0x10 /* ..(010)... */
#define IDX_011 0x18 /* ..(011)... */
#define IDX_100 0x20 /* ..(100)... */
#define IDX_101 0x28 /* ..(101)... */
#define IDX_110 0x30 /* ..(110)... */
#define IDX_111 0x38 /* ..(111)... */

/* r/m field in Addressing Mode Byte (32 bit mode) */
#define RM_EAX 0
#define RM_ECX 1
#define RM_EDX 2
#define RM_EBX 3
#define RM_ESP 4
#define RM_SIB 4 /* 100b uses also for SIB byte */
#define RM_EBP 5
#define RM_ESI 6
#define RM_EDI 7

/* jump condtion */
#define JC_JZ 0x04
#define JC_JG 0x0f
#define JC_JNZ 0x05
#define JC_JS 0x08
#define JC_JNS 0x09
#define JC_JLE 0x0e
#define JC_JL 0x0c

/* IA32(x86) Instructions */
/* mov */
#define NIM_MOV_RR 0x8b     /* MOV r/m r/m */
#define NIM_MOV_RI 0xb8     /* MOV r immd */
#define NIM_MOV_RB 0xb0    /* MOV r immd8 */
#define NIM_MOV2_RI 0xc7   /* MOV r/m immd (complex version)*/
#define NIM_MOV2_RB 0xc6   /* MOV r/m immd8 (complex version)*/

/* push and pop */
#define NIM_PUSH_R 0x50    /* PUSH reg */
#define NIM_PUSH_I 0x68    /* PUSH immd16/32 */
#define NIM_PUSH_B 0x6a    /* PUSH immd8 */
#define NIM_POP_R 0x58     /* POP reg */

/* Arithmetic Operators: add, sub, mul, div. */
#define NIM_ADD_RI 0x81     /* ADD r/m32, imm32 */
#define NIM_ADD_RB 0x80     /* ADD r/m32, imm8 */
#define NIM_ADD_RS 0x83     /* ADD r/m32, imm8, with sign expand */
#define NIM_ADD_AI 0x05     /* ADD ac, imm32 */
#define NIM_ADD_AB 0x04     /* ADD ac, imm8 */
#define NIM_ADD_RR 0x01     /* ADD r/m32 r/m32 */
#define NIM_ADD_RRI 0x03     /* ADD r/m32 r/m32 (inverse)*/

#define NIM_SUB_RI 0x81     /* SUB r/m32, imm32 */
#define NIM_SUB_RB 0x80     /* SUB/0 ib  r/m32(16), imm8 */
#define NIM_SUB_AI 0x27     /* SUB ac, imm32 */
#define NIM_SUB_AB 0x26     /* SUB ac, imm8 */
#define NIM_SUB_RR 0x29     /* SUB r/m32 r/m32 */

#define NIM_MUL_AR 0xf7     /* MUL ac, r/m32 */
#define NIM_IMUL_AR 0xf7    /* IMUL ac, r/m32 */
#define NIM_IMUL_RI 0x69    /* IMUL r/m32, immd */
#define NIM_IMUL_RB 0x6b    /* IMUL r/m32, immd8 */
#define NIM_IMUL_RR 0x0f    /* IMUL r/m32 r/m32 */
#define NIM_IMUL_RRPS 0xaf  /* IMUL r/m32 r/m32 postscript */

#define NIM_DIV_AR 0xf7     /* DIV ac, r/m32 */
#define NIM_IDIV_AR 0xf7    /* IDIV ac, r/m32 */

/* Logic Operators: and, or, not, xor */
#define NIM_AND_RR 0x23     /* AND r/m32 r/m32 */
#define NIM_AND_RI 0x81     /* AND r/m, immd32 */
#define NIM_AND_RB 0x80     /* AND r/m, immd8 */
#define NIM_AND_AI 0x25     /* AND acc, immd32 */
#define NIM_AND_AB 0x24     /* AND acc, immd8 */
#define NIM_OR_RR 0x0b      /* OR r/m32 r/m32 */
#define NIM_OR_RI 0x81      /* OR r/m, immd32 */
#define NIM_OR_RB 0x80      /* OR r/m, immd8 */
#define NIM_OR_AI 0x0d      /* OR acc, immd32 */
#define NIM_OR_AB 0x0c      /* OR acc, immd8 */
#define NIM_NOT_R 0xf7      /* NOT r/m32 */
#define NIM_XOR_RR 0x33     /* XOR r/m32 r/m32 */
#define NIM_XOR_RI 0x81     /* XOR r/m, immd32 */
#define NIM_XOR_RB 0x80     /* XOR r/m, immd8 */
#define NIM_XOR_AI 0x35     /* XOR acc, immd32 */
#define NIM_XOR_AB 0x34     /* XOR acc, immd8 */

/* type transform */
#define NIM_CDQ 0x99

/* call, leave, ret */
#define NIM_CALL_ND 0xe8    /* CALL disp (near, direct) */
#define NIM_CALL_NI 0xff    /* CALL r/m (near, indirect) */
#define NIM_LEAVE 0xc9
#define NIM_RET 0xc3        /* Return (near) */
#define NIM_RET_F 0xcb      /* Return (far) */

/* jump */
#define NIM_JMP_SD 0xeb     /* JMP disp8 (short, direct) */
#define NIM_JMP_ND 0xe9     /* JMP disp (near, direct) */
#define NIM_JMP_NI 0xff     /* JMP r/m (near, indirect) */
#define NIM_JCOND_S 0x70    /* Jcond disp8 (short) */
#define NIM_JCOND_N 0x0f    /* Jcond disp (near) */
/* cmp */
#define NIM_CMP_RR 0x3b     /* CMP r/m, r/m */
#define NIM_CMP_RI 0x81     /* CMP r/m, immd32 */
#define NIM_CMP_RB 0x80     /* CMP r/m, immd8 */
#define NIM_CMP_RS 0x83     /* CMP r/m, immd8 with sign expand */
#define NIM_CMP_AI 0x3d     /* CMP acc, immd32 */
#define NIM_CMP_AB 0x3c     /* CMP acc, immd8 */

#endif
