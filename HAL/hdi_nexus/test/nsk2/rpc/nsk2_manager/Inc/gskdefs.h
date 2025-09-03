/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied.
==============================================================================
=
=  Project Name :       NSK2
=  Component Name:      NSK2 Manager
=  File Name:           gskdefs.h
=  Author:              Michael Burns
=  Creation Date:       19 November 2009
=
=  Description:         NSK2 Manager GSK definitions           
=
============================================================================*/

#ifndef H_GSKDEFS
#define H_GSKDEFS

#include "nskmtyps.h"

#define GSKDATA_UNDEFINED_OVERLAY_INDEX  (-1)

/**************************/
/* GSK interrupts reasons */
/**************************/

#define NSK_REASON_COMMAND_EXIT_BIT     0
#define NSK_REASON_COMMAND_ILLEGAL_BIT  2
#define NSK_REASON_ILLEGAL_ACCESS_BIT   3
#define NSK_REASON_NSK2_RESET_BIT       4
#define NSK_REASON_NCPU_HANG_BIT        5
#define NSK_REASON_KTE_VALID_BIT        6

#define NSK_REASON_COMMAND_EXIT        (0x01UL << NSK_REASON_COMMAND_EXIT_BIT)
#define NSK_REASON_COMMAND_ILLEGAL     (0x01UL << NSK_REASON_COMMAND_ILLEGAL_BIT)
#define NSK_REASON_ILLEGAL_ACCESS      (0x01UL << NSK_REASON_ILLEGAL_ACCESS_BIT)
#define NSK_REASON_NSK2_RESET          (0x01UL << NSK_REASON_NSK2_RESET_BIT)
#define NSK_REASON_NCPU_HANG           (0x01UL << NSK_REASON_NCPU_HANG_BIT)
#define NSK_REASON_KTE_VALID           (0x01UL << NSK_REASON_KTE_VALID_BIT)

#define NSK_REASON_CMD_TERM_MASK       (NSK_REASON_COMMAND_EXIT    | \
                                        NSK_REASON_COMMAND_ILLEGAL | \
                                        NSK_REASON_NSK2_RESET      | \
                                        NSK_REASON_NCPU_HANG       | \
                                        NSK_REASON_KTE_VALID)
                                        
#define NSK_REASON_RESET_TERM_MASK     (NSK_REASON_COMMAND_EXIT    | \
                                        NSK_REASON_NSK2_RESET)

/****************/
/* GSK Commands */
/****************/

#define GSK_ASKM_PREPARATION_CMD      0x80U
#define GSK_AUTH_CONFIG_CMD           0x81U
#define GSK_AUTH_RESIDENT_CODE_CMD    0x82U
#define GSK_AUTH_OVERLAY_CODE_CMD     0x83U
#define GSK_FLUSH_CMD                 0x28U

/*******************/
/* GSK Address Map */
/*******************/

#define GSK_MEMORY_START_ADDR         0x0000U
#define GSK_ACPU_CMD_REG_ADDR         0xFC00U
#define GSK_ACPU_WARNING_REG_ADDR     0xFC04U
#define GSK_ACPU_ERROR_REG_ADDR       0xFC10U
#define GSK_TIME_EVENT_REG_ADDR       0xFC14U
#define GSK_MATCH_PAT_REG_ADDR        0xFC18U
#define GSK_BOOT_PERMIT_REG_ADDR      0xFC30U
#define GSK_AUTH_STATE_REG_ADDR       0xFC34U
#define GSK_KTE_SWITCHES_REG_ADDR     0xFC40U
#define GSK_KTE_VALID_REG_ADDR        0xFC4CU
#define GSK_GENERAL_OUTPUT_REG_ADDR   0xFC50U
#define GSK_OTPPUB_REG_ADDR           0xFC54U
#define GSK_OTPPUB_THIRDWORD_REG_ADDR 0xFC5CU
#define GSK_OTPPUB_LASTWORD_REG_ADDR  0xFC60U
#define GSK_EXCEPTION_COUNT_REG_ADDR  0xFC64U
#define GSK_EXCEPTION_CAUSE_REG_ADDR  0xFC68U
#define GSK_EXCEPTION_PC_REG_ADDR     0xFC6CU
#define GSK_VENVER_REG_ADDR           0xFC70U
#define GSK_PACKVER_REG_ADDR          0xFC74U
#define GSK_OTP_VALID_REG_ADDR        0xFC78U
#define GSK_CONF_GEN_PURP_REG_ADDR    0xFD80U
#define GSK_CONF_EXCEPT_MASK_REG_ADDR 0xFDF0U
#define GSK_CONF_BOUND_REG_ADDR       0xFDF4U
#define GSK_CONF_PARAM1_REG_ADDR      0xFDF8U
#define GSK_CONF_PARAM2_REG_ADDR      0xFDFCU

/***********************************/
/* Auth State Register Definitions */
/***********************************/

#define GSK_AUTH_STATE_PRE_CONF       0U
#define GSK_AUTH_STATE_PRE_RES        1U
#define GSK_AUTH_STATE_OVER_OFF       2U
#define GSK_AUTH_STATE_OVER_ON        3U

#define GSK_AUTH_STATE_MASK           0x3UL

/********************************/
/* OTP PUB Register Definitions */
/********************************/

#define GSK_OTPPUB_VID_OFFSET         BYTE_2_BIT_0_OFFSET
#define GSK_OTPPUB_VID_MASK           0xFFFFUL
#define GSK_OTPPUB_MINCONFVER_OFFSET  BYTE_1_BIT_0_OFFSET
#define GSK_OTPPUB_MINCONFVER_MASK    0xFFUL
#define GSK_OTPPUB_RSAINDEX_OFFSET    BYTE_0_BIT_4_OFFSET
#define GSK_OTPPUB_RSAINDEX_MASK      0xFUL

/*************************************/
/* Pack Version Register Definitions */
/*************************************/

#define GSK_PACK_VERSION_OFFSET       BYTE_2_BIT_0_OFFSET
#define GSK_PACK_VERSION_MASK         0xFFFFUL
#define GSK_VEN_MEMORY_SIZE_OFFSET    BYTE_0_BIT_0_OFFSET
#define GSK_VEN_MEMORY_SIZE_MASK      0x1FUL

/***********************************/
/* ConfParam1 Register Definitions */
/***********************************/

#define GSK_CONFPARAM1_CONFVER_OFFSET BYTE_1_BIT_0_OFFSET
#define GSK_CONFPARAM1_CONFVER_MASK   0x7UL

/***********************************/
/* ConfParam2 Register Definitions */
/***********************************/

#define GSK_CONFPARAM2_BOOT_CNT_MASK  0xFFUL

/**********************************/
/* ConfBound Register Definitions */
/**********************************/

#define GSK_CONFBOUND_BOUNDREY_MASK   BYTE_MASK
#define GSK_CONFBOUND_RESSTART_MASK   GSK_CONFBOUND_BOUNDREY_MASK

#define GSK_CONFBOUND_OVERSTART_OFFSET     BYTE_1_BIT_0_OFFSET
#define GSK_CONFBOUND_VAROVERSTART_OFFSET  BYTE_2_BIT_0_OFFSET

/***********************************/
/* BootPermit Register Definitions */
/***********************************/

#define GSK_BOOT_PERMIT_MASK          0x1UL

#endif /* #ifndef H_GSKDEFS */
