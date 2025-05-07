/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHSI
*  Task/Module Name    : DD (Depth Decider)
*  File Name           : mhsi_cc_depth_decider.c
*  Author              : Sairam Guddenti
*  Originated          : 04/05/2010
*
*  Description         : This file provides interface for Depth Decider.
*
******************************************************************************/

#ifndef __INC_MHSI_CC_DD_H__
#define __INC_MHSI_CC_DD_H__

/*! \file mhsi_cc_depth_decider.h
 *  \brief  Internal header file for DD component. It provides all the
 *          exposed data structures and interfaces from MHCH.
 */

/******************************************************************************
################################################################################
#                                 Defines of Depth Decider                    #
################################################################################
******************************************************************************/

#define MHSI_CC_DD_DELETE_FILES_FROM_THIS_SEGMENT   (0x00000001U)
/*
 * 24Kb size is reserved for directory.db file.
 * This memory is to store two directory files at a time and which is sector
 * alligned. Because On updates During Updates Box will have need to keep two
 * directory dbs for a long time
 */
#define MHSI_CC_DIRDB_RESERVED_MEMORY_SIZE             (24U * 1024U)

/*! @} */

/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_depth_decider_functions
 * @{
 */

MHSI_INT_STATUS MHSI_CC_DecideDepth(MHSI_LIST_INFO* file_list_info);

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
MHSI_INT_STATUS MHSI_CC_GetMemoryDiagnosticsBuffer(UBYTE* mem_diag_buffer);
#endif

/*! @} */

#endif /* __INC_MHSI_CC_DD_H__ */

