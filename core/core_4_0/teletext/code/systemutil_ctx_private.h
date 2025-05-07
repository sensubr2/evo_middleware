/*
    Copyright (c) NDS Limited 2005
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* 
    PROJECT      : $project $
    COMPONENT    : $component $ 
    INTERFACE    : $filename.h
    IDENTIFIER   : $Id   $
    CREATION     : $date $
    AUTHOR         $author $ 
    REVISION     : $revision $ 
    MODIFICATION : $Author:  $    $Date:  $    $Modtime:  $  
    DESCRIPTION  : Description of what the file is for.

	TODO - All above fields should be automatically extracted from clear case 
*/

#ifndef SYSTEMUTIL_CTX_PRIVATE_H_
#define SYSTEMUTIL_CTX_PRIVATE_H_

#ifndef MH_CORE_4_0_TTXT
#include <stdint.h>
#endif

#include "systemutil_ctx.h"

/** @brief Private definition of SYSTEMUTIL context structure */
struct SYSTEMUTIL_CTX_ContextTag
{
    uint32_t magic;
    SYSTEMUTIL_CTX_AllocMemFunc allocFn;
    SYSTEMUTIL_CTX_FreeMemFunc freeFn;
    SYSTEMUTIL_CTX_PrintMsgFunc printMsgFn;
    SYSTEMUTIL_CTX_PrintErrFunc printErrFn;
};

/** @brief Magic number of a valid SYSTEMUTIL context */
#define SYSTEMUTIL_CTX_MAGIC_VALID   (uint32_t) 0x87654321U
/** @brief Magic number of a invalid SYSTEMUTIL context */
#define SYSTEMUTIL_CTX_MAGIC_INVALID (uint32_t) 0xF0F0F0F0U

/** @brief Macro to check context magic number */
#define SYSTEMUTIL_CTX_IS_MAGIC_VALID(CTXPTR)   ((CTXPTR)->magic == SYSTEMUTIL_CTX_MAGIC_VALID)
/** @brief Macro to check context alignment within context table */
#define SYSTEMUTIL_CTX_IS_ALIGNED(CTXPTR) ((((uint8_t *)(CTXPTR) - (uint8_t *)&ContextTable[0]) % (int32_t) sizeof(SYSTEMUTIL_CTX_Context)) == 0)
/** @brief Macro to check that context belongs to context table */
#define SYSTEMUTIL_CTX_IS_CTX(CTXPTR)     (((CTXPTR) >= &ContextTable[0])  \
		                            && ((CTXPTR) < &ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX]))

/** @brief Macro to check that context is a valid context */
#define SYSTEMUTIL_CTX_IS_VALID(CTXPTR) (SYSTEMUTIL_CTX_IS_CTX(CTXPTR) \
		                              && SYSTEMUTIL_CTX_IS_ALIGNED(CTXPTR) \
		                              && SYSTEMUTIL_CTX_IS_MAGIC_VALID(CTXPTR))

/** @brief Macro for memory allocation.
    @warning  This macro assumes the existence of a SYSTEM_STATUS status variable, an E_ENTER declaration
              and an E_EXIT label in the outer block.
 */
#define SYSTEMUTIL_CTX_MALLOC(STATUS, RESULT, CAST, CTX, SIZE) \
{ \
	if (((CTX) == NULL) || !SYSTEMUTIL_CTX_IS_VALID(CTX) || ((CTX)->allocFn == NULL)) { STATUS = SYSTEMUTIL_STATUS_INVALID_OBJECT; E(STATUS); } \
	RESULT = CAST((CTX)->allocFn(SIZE)); \
}

/** @brief Macro for memory reallocation.
    @warning  This macro assumes the existence of a SYSTEM_STATUS status variable, an E_ENTER declaration
              and an E_EXIT label in the outer block.
    @todo to be implemented
 */
#define SYSTEMUTIL_CTX_REALLOC(STATUS, RESULT, CAST, CTX, PTR, SIZE)

/** @brief Macro for memory deallocation.
    @warning  This macro assumes the existence of an E_ENTER declaration
              and an E_EXIT label in the outer block.
 */
#define SYSTEMUTIL_CTX_FREE(STATUS, CTX, PTR) \
{ \
	SYSTEMUTIL_CTX_Context _ctx = CTX; \
	if ((_ctx == NULL) || !SYSTEMUTIL_CTX_IS_VALID(_ctx) || (_ctx->freeFn == NULL)) { STATUS = SYSTEMUTIL_STATUS_INVALID_OBJECT; E(STATUS); } \
	if(SYSTEM_STATUS_IS_OK(_ctx->freeFn(PTR))) { STATUS = SYSTEMUTIL_STATUS_OK; } else { STATUS = SYSTEMUTIL_STATUS_FAILED; } E(STATUS); \
    PTR = NULL; \
}

/** @brief Simple wrapper for memory allocation.
 */
#define SYSTEMUTIL_CTX_MALLOC_WRAPPER(CTX, SIZE)    ((NULL == (CTX))?(void*)NULL:(void*)(CTX)->allocFn(SIZE))
#define SYSTEMUTIL_CTX_FREE_WRAPPER(CTX, PTR)       (void) ((NULL == (CTX))?0U:(CTX)->freeFn(PTR))


/** @brief Macro for message log output */
#define SYSTEMUTIL_CTX_PRINTMSG(CTXPTR, MSG) \
	if (SYSTEMUTIL_CTX_IS_VALID(CTXPTR) && ((CTXPTR)->printMsgFn != NULL)) \
        { \
            (void) ((CTXPTR)->printMsgFn(MSG)); \
        }

/** @brief Macro for error log output */
#define SYSTEMUTIL_CTX_PRINTERR(CTXPTR, MSG) \
	if (SYSTEMUTIL_CTX_IS_VALID(CTXPTR) && ((CTXPTR)->printErrFn != NULL)) \
        { \
            (void) ((CTXPTR)->printErrFn(MSG)); \
        }

extern struct SYSTEMUTIL_CTX_ContextTag ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX];

#endif         /* SYSTEMUTIL_CTX_PRIVATE_H_ */
