/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:  XUTILS
*  Task/Module Name		:
*  File Name			:  tmpdebug.h
*  Author				:  Yigal Reiss
*  Originated			:
*
*  PURPOSE				: provide debug utilities for staticlist.
*						: This is a temporary debug utility, until a more general
*						: one is provided
******************************************************************************/

#ifndef TMPDEBUG_H
#define TMPDEBUG_H
#ifdef DEBUG

/******************       INCLUDES       ***********************************/
#include <stdio.h>
#include "XtvTypes.h"
//#include "mlc2general.h"

/* default value for ABORT, used in assert */
#ifdef NABORT
#define ABORT 0
#else
#define ABORT 1
#endif

/******************       DECLERATIONS       *******************************/
/*
* The following declerations are to avoid warnings.
* These functions should not be accessed directly
*/
void tmpdbg_assert(void *val, char *str, XBOOL abort);


/******************       API       ***********************************/

/*
* check the value of val.
* prints str if the check fails
* aborts if the check fails and the abort flag is on
*/
#define TMPASSERT(x)	tmpdbg_assert((void *)(x), "" #x, ABORT)

/*
* x is an operation
* asserts when in debug mode
* only performs the operation when DEBUG is defined
*/
#define TMPVERIFY(x) TMPASSERT(x)

/*
* x is a string to be displayed when an assert happens
* It defines the static function x() that should be passed to
* an assert statement. x() returns 0, failing the assertion.
* example:
* Begining of C file :
*
* YASSERT_STRING(OUT_OF_MEMORY)
*
* In the middle of the C file :
*
* switch (errCode) {
*     case MEM_FAILURE:
*		   YASSERT(OUT_OF_MEMORY());
*
*/
#define TMPASSERT_STRING(x) static char x (void) { return 0; }




#else /* DEBUG not defined*/

#define TMPASSERT(x)
#define TMPVERIFY(x)	x
#define TMPASSERT_STRING(x)

#endif /* DEBUG */

#endif /* TMPDEBUG_H */

