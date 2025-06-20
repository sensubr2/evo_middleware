/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Pinyin IME                                          *
*  File Name           :  ChinesePinyinAPI.c                                  *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Definitions of data types for Pinyin IME module     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#ifdef FEATURE_CHINESE_INPUT_METHOD

#ifndef _CHINESE_PINYIN_IME_TYPE_H_
#define _CHINESE_PINYIN_IME_TYPE_H_

/* Invalid node. Only used for trie tree node and candidat node pointers */
#define     PINYIN_IME_INVALID_NODE                     (0)

/* Return status of functions in Pinyin IME module */
typedef enum
{
    PINYIN_IME_STATUS_OK                = 0,    /* OK */
    PINYIN_IME_STATUS_INVALID_ARG       = 1,    /* Some of input arguments are invalid/illegal */
    PINYIN_IME_STATUS_INTERNAL_ERR      = 2,    /* Internal errors inside module happened */
    PINYIN_IME_STATUS_NO_CANDIDATES     = 3,    /* No candidates found for input */
    PINYIN_IME_STATUS_INIT_ERR          = 4,    /* Errors while initializing module */
    PINYIN_IME_STATUS_END               = 5,    /* End of status */
} PINYIN_IME_STATUS;

/* Basic data type definitions */
#ifdef WIN32_VC
/* UBYTE is not defined under WIN32_VC */
typedef     unsigned char   UBYTE;
/* Data type for length/count */
typedef     unsigned int    PINYIN_IME_SIZE_TYPE;

#define EPGE_ENTRY_DBG(param)
#define EPGE_EXIT_DBG(param)
#define EPGE_PINYIN_DBG(param)

/* BOOLEAN is not defined under WIN32 */
#ifndef FALSE
typedef enum
{
    FALSE = 0,
    TRUE
} BOOLEAN;
#endif

#else
#include "type.h"

/* Data type for length/count */
typedef     ULONG           PINYIN_IME_SIZE_TYPE;

#endif

#endif

#endif

