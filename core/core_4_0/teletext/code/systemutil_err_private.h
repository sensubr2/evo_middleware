/**
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 */

#ifndef SYSTEMUTIL_ERR_PRIVATE_H_
#define SYSTEMUTIL_ERR_PRIVATE_H_

#include "systemutil_ctx.h"

/******************************************************************************/
/* ERROR HANDLING MACROS                                                      */
/******************************************************************************/

/* Get rid of possible external macro definitions */

#undef E_DEF_MODULE
#undef E_ENTER
#undef E
#undef SYSTEMUTIL_FAIL_IF
#undef SYSTEMUTIL_FAIL_IF_NOT

/** @brief this macro creates a hidden variable containing the current file name.
           It shall be placed at the beginning of each file
 */
#define E_DEF_MODULE(FILENAMESTR) static const char systemutil_filename[] = FILENAMESTR

/** @brief this macro creates a hidden variable containing the current function name,
           and a hidden variable containing the line number, for error handling.
           it shall be placed at the beginning of each function which returns
           a SYSTEM_STATUS
 */
#define E_ENTER(FUNCSTR)          /*lint -e529 */ static const char systemutil_funcname[] = FUNCSTR; /*lint -e550 */ int32_t systemutil_line = 0

/** @brief this macro tests a SYSTEM_STATUS, and jumps to the E_EXIT label upon failure.
 */
#define E(ST) if ( ! (SYSTEM_STATUS_IS_OK((ST)) )) { systemutil_line = __LINE__; goto E_EXIT; }

/** @brief if the condition is true then set the status variable
           and jump to the E_EXIT label if status is not OK.
    @warning  This macro assumes the existence of a SYSTEM_STATUS status variable, an E_ENTER declaration
              and an E_EXIT label in the outer block.
 */
#define SYSTEMUTIL_FAIL_IF(COND, STATUS) { if (COND) { status = STATUS; E(status); } }

/** @brief if the condition is true then set the status variable
           and jump to the E_EXIT label if status is not OK.
    @warning  This macro assumes the existence of a SYSTEM_STATUS status variable, an E_ENTER declaration
              and an E_EXIT label in the outer block.
 */
#define SYSTEMUTIL_FAIL_IF_NOT(COND, STATUS) { if (!(COND)) { status = STATUS; E(status); } }

/** @brief if the condition is true then set the status variable
           and jump to the E_EXIT label if status is not OK.
    @warning  This macro assumes the existence of a SYSTEM_STATUS status variable, an E_ENTER declaration
              and an E_EXIT label in the outer block.
 */
#define SYSTEMUTIL_FAIL(STATUS) { status = STATUS; E(status); }

/** @brief call SYSTEMUTIL_COMMON_errlog with the hidden systemutil_funcname, systemutil_filename and
           line variables
 */
#define SYSTEMUTIL_FAILURE_LOG(CTXPTR, STATUS) SYSTEMUTIL_COMMON_errlog(CTXPTR, STATUS, systemutil_funcname, systemutil_filename, systemutil_line)

/******************************************************************************/
/* ERROR PRINTING FUNCTIONS                                                   */
/******************************************************************************/
#define SYSTEMUTIL_COMMON_LOGSTR_LEN 80U

const char *SYSTEMUTIL_COMMON_Status2Str(SYSTEM_STATUS status);
#ifdef MH_CORE_4_0_TTXT
#ifndef STBS
void    SYSTEMUTIL_COMMON_errlog(SYSTEMUTIL_CTX_Context ctx, SYSTEM_STATUS status,
                                 const char *funcName, const char *fileName, int32_t line);
#endif/*STBS*/
#endif/*MH_CORE_4_0_TTXT*/

#endif         /* SYSTEMUTIL_ERR_PRIVATE_H_ */
