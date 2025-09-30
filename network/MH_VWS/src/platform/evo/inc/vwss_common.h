/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef VWSS_COMMON_H_INCLUDED
#define VWSS_COMMON_H_INCLUDED

#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup VWSS_API
 * @{
 */
/******************************************************************************/

/* Constants and macros for method return status */
#define IS_PARAM_PRESENT(src_param, in_param, src_param_len) \
        (src_param_len == strlen(in_param) && !strncmp((char *)src_param, (char *)in_param, src_param_len))

/* Internal component helper to generate return codes. */
#ifndef _in_
    #define _in_
#endif

#ifndef _out_
    #define _out_
#endif

#ifndef _in_out_
    #define _in_out_
#endif


/* TODO Add further error return codes here */

/******************************************************************************/

/* Enumerations */

/* TODO Add common enumerations here */

/******************************************************************************/

/* Forward declaration of object handles */

/* TODO Add forward declarations here */

/******************************************************************************/

/* Miscellaneous type definitions */

/******************************************************************************/

/* TODO add common type definitions here */

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* VWSS_COMMON_H_INCLUDED */
