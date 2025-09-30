/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/*
 *  Automatically generated code from jasm.txt:
 *  also see cgen.awk or hgen.awk
 */

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <sii/jasm.h>
#include <sii/jasm-i386.h>

/* basic loaders */
#define load_byte(self, b) (((self)->fNc_buff)[(self)->fPc] = (b), (self)->fPc += 1)

static void
load_int(jasmFFunction *self, int immd)
{
    int i;
    byte *buf;

    buf = &self->fNc_buff[self->fPc];
    self->fPc += JASM_INT_SIZE;

    /* suppose the Little Endian */
    for (i = 0; i < JASM_INT_SIZE; i++) {
        *buf++ = immd & 0xff;
        immd >>= 8;
    }
}

static void
patch_jumps(jasmFFunction *self)
{
    int i, j;
    int jmp, label, pc_keep;

    pc_keep = self->fPc;
    for (i = 0; i < self->fNjumps; i++) {
        label = (self->fJump)[i].fTo;
        for (j = 0; j < self->fNlabels; j++) {
            if ((self->fLabel[j].fLabelNum) == label) {
                self->fPc = (self->fJump)[i].fFrom - JASM_INT_SIZE;
                load_int(self, self->fLabel[j].fPc - (self->fJump)[i].fFrom);
            }
        }
    }
    self->fPc = pc_keep;
}

/* for debug {{{ */
#define load_dummybyte(self) (((self)->fNc_buff)[(self)->fPc] = 0x77, (self)->fPc += 1)
/* debug fuctions */

/* dump jit object for debug */
void
jasmFFunction_Debugdump(jasmFFunction *self)
{
    int i;

    printf("*** Debug dump of jit object.\n");
    printf("pc = %d, num of local vars = %d\n", self->fPc, self->fNvars);
    printf("Native code buffer dump:");
    for (i = 0; i < (self->fPc); i++) {
        if (i % 8 == 0 ) {
            printf("\n\t0x%04x:", i);
        }
        printf(" %02x", self->fNc_buff[i]);
    }
    printf("\n");

    printf("Labels dump:\n");
    for (i = 0; i < (self->fNlabels); i++) {
        printf("\tlabel '%d':", (self->fLabel)[i].fLabelNum);
        printf("\t%04d(0x%04x)\n", (self->fLabel)[i].fPc, self->fLabel[i].fPc);
    }

    printf("Jumps dump:\n");
    for (i = 0; i < (self->fNjumps); i++) {
        printf("\tFrom:0x%04x;", (self->fJump)[i].fFrom);
        printf("\tTo:label '%d'\n", self->fJump[i].fTo);
    }

    /* printf("Symbol table is not implemented.\n\n"); */
}

/* load n dummy bytes to native code buffer */
void
jasmFFunction_LoadDummybyte(jasmFFunction *self, int n)
{
    int i;
    for (i = 0; i < n; i++)
        load_dummybyte(self);
}

/* }}} */

/* jit control functions */
/* new jit object */
jasmFFunction *
jasmFFunction_New(int nvars)
{
    jasmFFunction *newjit;
    newjit = malloc(sizeof(jasmFFunction));
    newjit->fPc = 0;
    newjit->fNvars = nvars;
    newjit->fNc_buff = malloc(sizeof(char) * JASM_BUFF_INITSIZE);
    newjit->fNlabels = 0;
    newjit->fLabel = malloc(sizeof(jasmFLabel) * JASM_LABEL_INITSIZE);
    newjit->fNjumps = 0;
    newjit->fJump =  malloc(sizeof(jasmFLabel) * JASM_LABEL_INITSIZE);
    newjit->fSymbols = NULL;

    return newjit;
}

/* delete jit object */
void
jasmFFunction_Delete(jasmFFunction *self)
{
    free(self->fNc_buff);
    free(self->fLabel);
    free(self);
}

/* activate jit object */
jit_i_ptr
jasmFFunction_Activate(jasmFFunction *self)
{
    patch_jumps(self);
    return (jit_i_ptr)self->fNc_buff;
}

/* return address of jit object */
byte *
jasmFFunction_Address(jasmFFunction *self)
{
    return self->fNc_buff;
}


/* macro loaders */

/* macro for prologue */
void
jasmFFunction_MpPrologue(jasmFFunction *self)
{
    /* push %ebp */
    load_byte(self, NIM_PUSH_R | REG_EBP);
    /* mov %ebp %esp */
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD3 | RF_EBP | RM_ESP);
    /* sub %esp $(nvars * 4) if local vars are used. */
    if (self->fNvars != 0) {
	load_byte(self, NIM_SUB_RB);
	load_byte(self, MF_MOD3 | IDX_101 | RM_ESP);
	load_byte(self, (self->fNvars) * 4);
    }
}

/* macro for epilogue */
void
jasmFFunction_MpEpilogue(jasmFFunction *self)
{
    load_byte(self, NIM_LEAVE);
    load_byte(self, NIM_RET);
}

/* macro for get nth arg to acc */
void
jasmFFunction_MpGetArg2Acc(jasmFFunction *self, int arg)
{
    int depth;
    depth = (arg + 1) * 4;
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD1 | RF_EAX | RM_EBP);
    load_byte(self, depth);
}

/* macro for get nth arg to nth reg */
void
jasmFFunction_MpGetArg2Reg(jasmFFunction *self, int arg, int reg)
{
    int depth;
    depth = (arg + 1) * 4;
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD1 | (reg << 3) | RM_EBP);
    load_byte(self, depth);
}

/* macro for labeling */
void
jasmFFunction_MpLabel(jasmFFunction *self, int label)
{
    (self->fLabel)[self->fNlabels].fLabelNum = label;
    (self->fLabel)[self->fNlabels].fPc = self->fPc;
    self->fNlabels++;
}

/* macro for stack cleaning after Call */
void
jasmFFunction_MpShrinkStack(jasmFFunction *self, int size)
{
    int bytesize;
    bytesize = size * 4;
    load_byte(self, NIM_ADD_RI);
    load_byte(self, MF_MOD3 | IDX_000 | RM_ESP);
    load_int(self, bytesize);
}

/* instruction loaders */

/* arithmetic operators */

/* ADD acc $immd */
void
jasmFFunction_OpAdd_ai(jasmFFunction *self, int immd)
{
    if ((0 <= immd) && (immd < 256)) {
	load_byte(self, NIM_ADD_AB);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_ADD_AI);
	load_int(self, immd);
    }
}

/* ADD reg $immd */
void
jasmFFunction_OpAdd_ri(jasmFFunction *self, int reg, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_ADD_RB);
	load_byte(self, MF_MOD3 | IDX_000 | reg);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_ADD_RI);
	load_byte(self, MF_MOD3 | IDX_000 | reg);
	load_int(self, immd);
    }
}

/* ADD reg0 reg1 */
void
jasmFFunction_OpAdd_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_ADD_RR);
    load_byte(self, MF_MOD3 | (reg1 << 3) | reg0);
}

/* ADD locvar reg */
void
jasmFFunction_OpAdd_lr(jasmFFunction *self, int nth_lvar, int reg)
{
    int disp;
    disp =  4 * (nth_lvar - (self->fNvars) - 1);
    load_byte(self, NIM_ADD_RR);
    load_byte(self, MF_MOD1 | (reg << 3) | RM_EBP);
    load_byte(self, disp);
}

/* ADD locvar immd */
void
jasmFFunction_OpAdd_li(jasmFFunction *self, int nth_lvar, int immd)
{
    int disp;
    disp =  4 * (nth_lvar - (self->fNvars) - 1);
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_ADD_RS);
	load_byte(self, MF_MOD1 | IDX_000 | RM_EBP);
	load_byte(self, disp);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_ADD_RI);
	load_byte(self, MF_MOD3 | IDX_000 | RM_EBP);
	load_byte(self, disp);
	load_int(self, immd);
    }
}

/* ADD reg arg */
void
jasmFFunction_OpAdd_rg(jasmFFunction *self, int reg, int nth_arg)
{
    int disp;
    disp = 4 * (nth_arg + 1);
    load_byte(self, NIM_ADD_RRI);
    load_byte(self, MF_MOD1 | RF_EAX | RM_EBP);
    load_byte(self, disp);
}

/* SUB acc $immd */
void
jasmFFunction_OpSub_ai(jasmFFunction *self, int immd)
{
    if ((0 <= immd) && (immd < 256)) {
	load_byte(self, NIM_SUB_AB);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_SUB_AI);
	load_int(self, immd);
    }
}

/* SUB reg $immd */
void
jasmFFunction_OpSub_ri(jasmFFunction *self, int reg, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_SUB_RB);
	load_byte(self, MF_MOD3 | IDX_101 | reg);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_SUB_RI);
	load_byte(self, MF_MOD3 | IDX_000 | reg);
	load_int(self, immd);
    }
}

/* SUB reg0 reg1 */
void
jasmFFunction_OpSub_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_SUB_RR);
    load_byte(self, MF_MOD3 | (reg1 << 3) | reg0);
}

/* MUL reg (to acc) */
void
jasmFFunction_OpMul_ar(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_MUL_AR);
    load_byte(self, MF_MOD3 | IDX_100 | reg);
}

/* IMUL reg (to acc) */
void
jasmFFunction_OpImul_ar(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_IMUL_AR);
    load_byte(self, MF_MOD3 | IDX_101 | reg);
}

/* IMUL reg $immd */
void
jasmFFunction_OpImul_ri(jasmFFunction *self, int reg, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_IMUL_RB);
	load_byte(self, MF_MOD3 | (reg << 3) | reg);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_IMUL_RI);
	load_byte(self, MF_MOD3 | (reg << 3) | reg);
	load_int(self, immd);
    }
}

/* IMUL reg0 reg1 */
void
jasmFFunction_OpImul_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_IMUL_RR);
    load_byte(self, NIM_IMUL_RRPS);
    load_byte(self, MF_MOD3 | (reg0 << 3) | reg1);
}

/* IMUL reg arg */
void
jasmFFunction_OpImul_rg(jasmFFunction *self, int reg, int nth_arg)
{
    int disp;
    disp = 4 * (nth_arg + 1);
    load_byte(self, NIM_IMUL_RR);
    load_byte(self, NIM_IMUL_RRPS);
    load_byte(self, MF_MOD1 | RF_EAX | RM_EBP);
    load_byte(self, disp);
}

/* DIV reg (to acc) */
void
jasmFFunction_OpDiv_ar(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_CDQ);
    load_byte(self, NIM_DIV_AR);
    load_byte(self, MF_MOD3 | IDX_110 | reg);
}

/* IDIV reg (to acc) */
void
jasmFFunction_OpIdiv_ar(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_CDQ);
    load_byte(self, NIM_IDIV_AR);
    load_byte(self, MF_MOD3 | IDX_111 | reg);
}

/* MOD reg (to acc) */
void
jasmFFunction_OpMod_ar(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_CDQ);
    load_byte(self, NIM_DIV_AR);
    load_byte(self, MF_MOD3 | IDX_110 | reg);
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD3 | RF_EAX | RM_EDX);
}

/* IMOD reg (to acc) */
void
jasmFFunction_OpImod_ar(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_CDQ);
    load_byte(self, NIM_IDIV_AR);
    load_byte(self, MF_MOD3 | IDX_111 | reg);
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD3 | RF_EAX | RM_EDX);
}

/* logic operators */

/* AND reg0 reg1 */
void
jasmFFunction_OpAnd_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_AND_RR);
    load_byte(self, MF_MOD3 | (reg0 << 3) | reg1);
}

/* AND reg immd */
void
jasmFFunction_OpAnd_ri(jasmFFunction *self, int reg, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_AND_RB);
	load_byte(self, MF_MOD3 | IDX_100 | reg);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_AND_RI);
	load_byte(self, MF_MOD3 | IDX_100 | reg);
	load_int(self, immd);
    }
}

/* AND acc immd */
void
jasmFFunction_OpAnd_ai(jasmFFunction *self, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_AND_AB);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_AND_AI);
	load_int(self, immd);
    }
}

/* OR reg0 reg1 */
void
jasmFFunction_OpOr_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_OR_RR);
    load_byte(self, MF_MOD3 | (reg0 << 3) | reg1);
}

/* OR reg immd */
void
jasmFFunction_OpOr_ri(jasmFFunction *self, int reg, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_OR_RB);
	load_byte(self, MF_MOD3 | IDX_001 | reg);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_OR_RI);
	load_byte(self, MF_MOD3 | IDX_001 | reg);
	load_int(self, immd);
    }
}

/* OR acc immd */
void
jasmFFunction_OpOr_ai(jasmFFunction *self, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_OR_AB);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_OR_AI);
	load_int(self, immd);
    }
}

/* NOT reg */
void
jasmFFunction_OpNot_r(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_NOT_R);
    load_byte(self, MF_MOD3 | IDX_010 | reg);
}

/* XOR reg0 reg1 */
void
jasmFFunction_OpXor_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_XOR_RR);
    load_byte(self, MF_MOD3 | (reg0 << 3) | reg1);
}

/* XOR reg immd */
void
jasmFFunction_OpXor_ri(jasmFFunction *self, int reg, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_XOR_RB);
	load_byte(self, MF_MOD3 | IDX_110 | reg);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_XOR_RI);
	load_byte(self, MF_MOD3 | IDX_110 | reg);
	load_int(self, immd);
    }
}

/* XOR acc immd */
void
jasmFFunction_OpXor_ai(jasmFFunction *self, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_XOR_AB);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_XOR_AI);
	load_int(self, immd);
    }
}

/* compare */

/* CMP reg0 reg1 */
void
jasmFFunction_OpCmp_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_CMP_RR);
    load_byte(self, MF_MOD3 | (reg0 << 3) | reg1);
}

/* CMP reg immd */
void
jasmFFunction_OpCmp_ri(jasmFFunction *self, int reg, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_CMP_RB);
	load_byte(self, MF_MOD3 | IDX_111 | reg);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_CMP_RI);
	load_byte(self, MF_MOD3 | IDX_111 | reg);
	load_int(self, immd);
    }
}

/* CMP acc immd */
void
jasmFFunction_OpCmp_ai(jasmFFunction *self, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_CMP_AB);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_CMP_AI);
	load_int(self, immd);
    }
}

/* CMP arg immd */
void
jasmFFunction_OpCmp_gi(jasmFFunction *self, int nth_arg, int immd)
{
    int disp;
    disp = 4 * (nth_arg + 1);
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_CMP_RS);
	load_byte(self, MF_MOD1 | IDX_111 | RM_EBP);
	load_byte(self, disp);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_CMP_RI);
	load_byte(self, MF_MOD1 | IDX_111 | RM_EBP);
	load_byte(self, disp);
	load_int(self, immd);
    }
}

/* CMP reg arg */
void
jasmFFunction_OpCmp_rg(jasmFFunction *self, int reg, int nth_arg)
{
    int disp;
    disp =  4 * (nth_arg + 1);
    load_byte(self, NIM_CMP_RR);
    load_byte(self, MF_MOD1 | (reg << 3) | RM_EBP);
    load_byte(self, disp);
}

/* regsiter transfars, load, store */

/* MOV reg0 reg1 */
void
jasmFFunction_OpMov_rr(jasmFFunction *self, int reg0, int reg1)
{
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD3 | (reg0 << 3) | reg1);
}

/* Mov reg immd */
void
jasmFFunction_OpMov_ri(jasmFFunction *self, int reg, int immd)
{
    load_byte(self, NIM_MOV_RI | reg);
    load_int(self, immd);
}

/* Mov localvar immd */
void
jasmFFunction_OpMov_li(jasmFFunction *self, int nth_lvar, int immd)
{
    int disp;
    disp =  4 * (nth_lvar - (self->fNvars) - 1);
    load_byte(self, NIM_MOV2_RI);
    load_byte(self, MF_MOD1 | IDX_000 | RM_EBP);
    load_byte(self, disp);
    load_int(self, immd);
}

/* Mov reg localvar */
void
jasmFFunction_OpMov_rl(jasmFFunction *self, int reg, int nth_lvar)
{
    int disp;
    disp =  4 * (nth_lvar - (self->fNvars) - 1);
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD1 | (reg << 3) | RM_EBP);
    load_byte(self, disp);
}

/* Mov reg arg */
void
jasmFFunction_OpMov_rg(jasmFFunction *self, int reg, int nth_arg)
{
    int disp;
    disp =  4 * (nth_arg + 1);
    load_byte(self, NIM_MOV_RR);
    load_byte(self, MF_MOD1 | (reg << 3) | RM_EBP);
    load_byte(self, disp);
}

/* Jumps */

/* JMP label */
void
jasmFFunction_OpJmp_l(jasmFFunction *self, int label)
{
    load_byte(self, NIM_JMP_ND);
    load_int(self, JASM_DUMMY_DISP);
    (self->fJump)[self->fNjumps].fFrom = self->fPc;
    (self->fJump)[self->fNjumps].fTo = label;
    self->fNjumps++;
}

/* Jcond condtion */
void
jasmFFunction_OpJcond_l(jasmFFunction *self, int label, byte condi)
{
    load_byte(self, NIM_JCOND_N);
    load_byte(self, 0x80 | condi);
    load_int(self, JASM_DUMMY_DISP);
    (self->fJump)[self->fNjumps].fFrom = self->fPc;
    (self->fJump)[self->fNjumps].fTo = label;
    self->fNjumps++;
}

/* Push and Pop */

/* Push reg */
void
jasmFFunction_OpPush_r(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_PUSH_R | reg);
}

/* Push immd */
void
jasmFFunction_OpPush_i(jasmFFunction *self, int immd)
{
    if ((-128 < immd) && (immd < 128)) {
	load_byte(self, NIM_PUSH_B);
	load_byte(self, immd);
    } else {
	load_byte(self, NIM_PUSH_I);
	load_int(self, immd);
    }
}

/* Pop reg */
void
jasmFFunction_OpPop_r(jasmFFunction *self, int reg)
{
    load_byte(self, NIM_POP_R | reg);
}

/* Call, Return, etc. */

/* Leave */
void
jasmFFunction_OpLeave(jasmFFunction *self)
{
    load_byte(self, NIM_LEAVE);
}

/* Return */
void
jasmFFunction_OpRet(jasmFFunction *self)
{
    load_byte(self, NIM_RET);
}

/* Call disp (near) */
void
jasmFFunction_OpCall_i(jasmFFunction *self, int disp)
{
    load_byte(self, NIM_CALL_ND);
    load_int(self, disp);
}

/* Call reg (near) */
void
jasmFFunction_OpCall_r(jasmFFunction *self, int reg)
{
    load_byte(self,  NIM_CALL_NI);
    load_byte(self,  MF_MOD3 | IDX_010 | reg);
}
