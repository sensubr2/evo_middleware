/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : Internal MDM - MDA defines
*  File Name            : mdm_mda_internal.h
*  Author               : Mahind PG
*  Originated           :
*
*  Description          :  Agent Internal MDA Defines
*
*******************************************************************************/
#ifndef __INC_MDA_INTERNAL__
#define __INC_MDA_INTERNAL__

/*! \file mdm_mda_internal.h
 *  \brief  Internal header file for MDA Agent component.
 */

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
##############################################################
#                                 Defines of MDA.                             #
##############################################################
******************************************************************************/


/*!======================================================*/
/*  ==================ENUMERATIONS =========================*/
/*  ======================================================*/

/* MDM Data Type mapping for filling the data into into p_data */
typedef enum _MDM_MDA_DATATYPE_
{
    MDM_MDA_DATATYPE_NONE,
    MDM_MDA_DATATYPE_BOOL,
    MDM_MDA_DATATYPE_USHORT,
    MDM_MDA_DATATYPE_ULONG,
    MDM_MDA_DATATYPE_SYSTEM_STRING,
    MDM_MDA_DATATYPE_DATA_SYS_STRING
} MDM_MDA_DATATYPE;

/* =========================================================*/


#ifdef __cplusplus
}
#endif

#endif /*! __INC_MDA_INTERNAL__ */

