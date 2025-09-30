/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/*
 * Rapid prototyping for Warp assembler library (header file).
 */

#ifndef JASM_H
#define JASM_H

/*
 * for cast to activate a jit function (which return value is int)
 */
typedef int (*jit_i_ptr)();

/*
 * Data structures
 */
#define byte unsigned char
typedef struct jasmFLabel_ jasmFLabel;
struct jasmFLabel_ {
    int fLabelNum;
    int fPc;
};

typedef struct jasmFJump_ jasmFJump;
struct jasmFJump_ {
    int fFrom; /* pc */
    int fTo;   /* label num */
};

typedef struct jasmFFunction_ jasmFFunction;
struct jasmFFunction_ {
    byte *fNc_buff;
    int fPc;
    int fNvars;
    int fNlabels;
    jasmFLabel *fLabel;
    int fNjumps;
    jasmFJump *fJump;
    int *fSymbols; /* symbols' table */
};

/*
 *  general constants (for the both of IA32(x86) and ARM)
 */

#define JASM_BUFF_INITSIZE 4096
#define JASM_LABEL_INITSIZE 32

/* Errors */
#define JASM_OK 1
#define JASM_MALLOC_ERR 0
#define JASM_INT_SIZE 4

/* DUMMY DATA */
#define JASM_DUMMY_INT 0
#define JASM_DUMMY_BYTE 0
#define JASM_DUMMY_DISP 0
#define JASM_DUMMY_ADDRESS 0

/*
 * jit functions
 */

/* debug fuctions */
#define jasmFFunction_Debugdump000 jasmFFunction_Debugdump
void jasmFFunction_Debugdump(jasmFFunction *self); /* dump jit object for debug */
#define jasmFFunction_LoadDummybyte001 jasmFFunction_LoadDummybyte
void jasmFFunction_LoadDummybyte(jasmFFunction *self, int n); /* load n dummy bytes to native code buffer */
/* jit control functions */
#define jasmFFunction_New002 jasmFFunction_New
jasmFFunction *jasmFFunction_New(int nvars); /* new jit object */
#define jasmFFunction_Delete003 jasmFFunction_Delete
void jasmFFunction_Delete(jasmFFunction *self); /* delete jit object */
#define jasmFFunction_Activate004 jasmFFunction_Activate
jit_i_ptr jasmFFunction_Activate(jasmFFunction *self); /* activate jit object */
#define jasmFFunction_Address005 jasmFFunction_Address
byte *jasmFFunction_Address(jasmFFunction *self); /* return address of jit object */
/* macro loaders */
#define jasmFFunction_MpPrologue006 jasmFFunction_MpPrologue
void jasmFFunction_MpPrologue(jasmFFunction *self); /* macro for prologue */
#define jasmFFunction_MpEpilogue007 jasmFFunction_MpEpilogue
void jasmFFunction_MpEpilogue(jasmFFunction *self); /* macro for epilogue */
#define jasmFFunction_MpGetArg2Acc008 jasmFFunction_MpGetArg2Acc
void jasmFFunction_MpGetArg2Acc(jasmFFunction *self, int arg); /* macro for get nth arg to acc */
#define jasmFFunction_MpGetArg2Reg009 jasmFFunction_MpGetArg2Reg
void jasmFFunction_MpGetArg2Reg(jasmFFunction *self, int arg, int reg); /* macro for get nth arg to nth reg */
#define jasmFFunction_MpLabel010 jasmFFunction_MpLabel
void jasmFFunction_MpLabel(jasmFFunction *self, int label); /* macro for labeling */
#define jasmFFunction_MpShrinkStack011 jasmFFunction_MpShrinkStack
void jasmFFunction_MpShrinkStack(jasmFFunction *self, int size); /* macro for stack cleaning after Call */
/* instruction loaders */
/* arithmetic operators */
#define jasmFFunction_OpAdd_ai012 jasmFFunction_OpAdd_ai
void jasmFFunction_OpAdd_ai(jasmFFunction *self, int immd); /* ADD acc $immd */
#define jasmFFunction_OpAdd_ri013 jasmFFunction_OpAdd_ri
void jasmFFunction_OpAdd_ri(jasmFFunction *self, int reg, int immd); /* ADD reg $immd */
#define jasmFFunction_OpAdd_rr014 jasmFFunction_OpAdd_rr
void jasmFFunction_OpAdd_rr(jasmFFunction *self, int reg0, int reg1); /* ADD reg0 reg1 */
#define jasmFFunction_OpAdd_lr015 jasmFFunction_OpAdd_lr
void jasmFFunction_OpAdd_lr(jasmFFunction *self, int nth_lvar, int reg); /* ADD locvar reg */
#define jasmFFunction_OpAdd_li016 jasmFFunction_OpAdd_li
void jasmFFunction_OpAdd_li(jasmFFunction *self, int nth_lvar, int immd); /* ADD locvar immd */
#define jasmFFunction_OpAdd_rg017 jasmFFunction_OpAdd_rg
void jasmFFunction_OpAdd_rg(jasmFFunction *self, int reg, int nth_arg); /* ADD reg arg */
#define jasmFFunction_OpSub_ai018 jasmFFunction_OpSub_ai
void jasmFFunction_OpSub_ai(jasmFFunction *self, int immd); /* SUB acc $immd */
#define jasmFFunction_OpSub_ri019 jasmFFunction_OpSub_ri
void jasmFFunction_OpSub_ri(jasmFFunction *self, int reg, int immd); /* SUB reg $immd */
#define jasmFFunction_OpSub_rr020 jasmFFunction_OpSub_rr
void jasmFFunction_OpSub_rr(jasmFFunction *self, int reg0, int reg1); /* SUB reg0 reg1 */
#define jasmFFunction_OpMul_ar021 jasmFFunction_OpMul_ar
void jasmFFunction_OpMul_ar(jasmFFunction *self, int reg); /* MUL reg (to acc) */
#define jasmFFunction_OpImul_ar022 jasmFFunction_OpImul_ar
void jasmFFunction_OpImul_ar(jasmFFunction *self, int reg); /* IMUL reg (to acc) */
#define jasmFFunction_OpImul_ri023 jasmFFunction_OpImul_ri
void jasmFFunction_OpImul_ri(jasmFFunction *self, int reg, int immd); /* IMUL reg $immd */
#define jasmFFunction_OpImul_rr024 jasmFFunction_OpImul_rr
void jasmFFunction_OpImul_rr(jasmFFunction *self, int reg0, int reg1); /* IMUL reg0 reg1 */
#define jasmFFunction_OpImul_rg025 jasmFFunction_OpImul_rg
void jasmFFunction_OpImul_rg(jasmFFunction *self, int reg, int nth_arg); /* IMUL reg arg */
#define jasmFFunction_OpDiv_ar026 jasmFFunction_OpDiv_ar
void jasmFFunction_OpDiv_ar(jasmFFunction *self, int reg); /* DIV reg (to acc) */
#define jasmFFunction_OpIdiv_ar027 jasmFFunction_OpIdiv_ar
void jasmFFunction_OpIdiv_ar(jasmFFunction *self, int reg); /* IDIV reg (to acc) */
#define jasmFFunction_OpMod_ar028 jasmFFunction_OpMod_ar
void jasmFFunction_OpMod_ar(jasmFFunction *self, int reg); /* MOD reg (to acc) */
#define jasmFFunction_OpImod_ar029 jasmFFunction_OpImod_ar
void jasmFFunction_OpImod_ar(jasmFFunction *self, int reg); /* IMOD reg (to acc) */
/* logic operators */
#define jasmFFunction_OpAnd_rr030 jasmFFunction_OpAnd_rr
void jasmFFunction_OpAnd_rr(jasmFFunction *self, int reg0, int reg1); /* AND reg0 reg1 */
#define jasmFFunction_OpAnd_ri031 jasmFFunction_OpAnd_ri
void jasmFFunction_OpAnd_ri(jasmFFunction *self, int reg, int immd); /* AND reg immd */
#define jasmFFunction_OpAnd_ai032 jasmFFunction_OpAnd_ai
void jasmFFunction_OpAnd_ai(jasmFFunction *self, int immd); /* AND acc immd */
#define jasmFFunction_OpOr_rr033 jasmFFunction_OpOr_rr
void jasmFFunction_OpOr_rr(jasmFFunction *self, int reg0, int reg1); /* OR reg0 reg1 */
#define jasmFFunction_OpOr_ri034 jasmFFunction_OpOr_ri
void jasmFFunction_OpOr_ri(jasmFFunction *self, int reg, int immd); /* OR reg immd */
#define jasmFFunction_OpOr_ai035 jasmFFunction_OpOr_ai
void jasmFFunction_OpOr_ai(jasmFFunction *self, int immd); /* OR acc immd */
#define jasmFFunction_OpNot_r036 jasmFFunction_OpNot_r
void jasmFFunction_OpNot_r(jasmFFunction *self, int reg); /* NOT reg */
#define jasmFFunction_OpXor_rr037 jasmFFunction_OpXor_rr
void jasmFFunction_OpXor_rr(jasmFFunction *self, int reg0, int reg1); /* XOR reg0 reg1 */
#define jasmFFunction_OpXor_ri038 jasmFFunction_OpXor_ri
void jasmFFunction_OpXor_ri(jasmFFunction *self, int reg, int immd); /* XOR reg immd */
#define jasmFFunction_OpXor_ai039 jasmFFunction_OpXor_ai
void jasmFFunction_OpXor_ai(jasmFFunction *self, int immd); /* XOR acc immd */
/* compare */
#define jasmFFunction_OpCmp_rr040 jasmFFunction_OpCmp_rr
void jasmFFunction_OpCmp_rr(jasmFFunction *self, int reg0, int reg1); /* CMP reg0 reg1 */
#define jasmFFunction_OpCmp_ri041 jasmFFunction_OpCmp_ri
void jasmFFunction_OpCmp_ri(jasmFFunction *self, int reg, int immd); /* CMP reg immd */
#define jasmFFunction_OpCmp_ai042 jasmFFunction_OpCmp_ai
void jasmFFunction_OpCmp_ai(jasmFFunction *self, int immd); /* CMP acc immd */
#define jasmFFunction_OpCmp_gi043 jasmFFunction_OpCmp_gi
void jasmFFunction_OpCmp_gi(jasmFFunction *self, int nth_arg, int immd); /* CMP arg immd */
#define jasmFFunction_OpCmp_rg044 jasmFFunction_OpCmp_rg
void jasmFFunction_OpCmp_rg(jasmFFunction *self, int reg, int nth_arg); /* CMP reg arg */
/* regsiter transfars, load, store */
#define jasmFFunction_OpMov_rr045 jasmFFunction_OpMov_rr
void jasmFFunction_OpMov_rr(jasmFFunction *self, int reg0, int reg1); /* MOV reg0 reg1 */
#define jasmFFunction_OpMov_ri046 jasmFFunction_OpMov_ri
void jasmFFunction_OpMov_ri(jasmFFunction *self, int reg, int immd); /* Mov reg immd */
#define jasmFFunction_OpMov_li047 jasmFFunction_OpMov_li
void jasmFFunction_OpMov_li(jasmFFunction *self, int nth_lvar, int immd); /* Mov localvar immd */
#define jasmFFunction_OpMov_rl048 jasmFFunction_OpMov_rl
void jasmFFunction_OpMov_rl(jasmFFunction *self, int reg, int nth_lvar); /* Mov reg localvar */
#define jasmFFunction_OpMov_rg049 jasmFFunction_OpMov_rg
void jasmFFunction_OpMov_rg(jasmFFunction *self, int reg, int nth_arg); /* Mov reg arg */
/* Jumps */
#define jasmFFunction_OpJmp_l050 jasmFFunction_OpJmp_l
void jasmFFunction_OpJmp_l(jasmFFunction *self, int label); /* JMP label */
#define jasmFFunction_OpJcond_l051 jasmFFunction_OpJcond_l
void jasmFFunction_OpJcond_l(jasmFFunction *self, int label, byte condi); /* Jcond condtion */
/* Push and Pop */
#define jasmFFunction_OpPush_r052 jasmFFunction_OpPush_r
void jasmFFunction_OpPush_r(jasmFFunction *self, int reg); /* Push reg */
#define jasmFFunction_OpPush_i053 jasmFFunction_OpPush_i
void jasmFFunction_OpPush_i(jasmFFunction *self, int immd); /* Push immd */
#define jasmFFunction_OpPop_r054 jasmFFunction_OpPop_r
void jasmFFunction_OpPop_r(jasmFFunction *self, int reg); /* Pop reg */
/* Call, Return, etc. */
#define jasmFFunction_OpLeave055 jasmFFunction_OpLeave
void jasmFFunction_OpLeave(jasmFFunction *self); /* Leave */
#define jasmFFunction_OpRet056 jasmFFunction_OpRet
void jasmFFunction_OpRet(jasmFFunction *self); /* Return */
#define jasmFFunction_OpCall_i057 jasmFFunction_OpCall_i
void jasmFFunction_OpCall_i(jasmFFunction *self, int disp); /* Call disp (near) */
#define jasmFFunction_OpCall_r058 jasmFFunction_OpCall_r
void jasmFFunction_OpCall_r(jasmFFunction *self, int reg); /* Call reg (near) */
#endif
