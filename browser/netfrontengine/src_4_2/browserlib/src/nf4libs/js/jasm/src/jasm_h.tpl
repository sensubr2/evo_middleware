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

