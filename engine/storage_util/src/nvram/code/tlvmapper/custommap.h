/*******************************************************************************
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
 *  Project Name         : App Engine
 *  Task/Module Name     : Application/CUSTOM MAPPER
 *  File Name            : custommap.h
 *  Author               : Abhoy Goyal
 *  Originated           : 24-02-2012
 *
 *  Description          : Interface to deal with Custom Application nvram mapping
 *
 *******************************************************************************/
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

#ifndef _CUSTOM_MAP_H_
#define _CUSTOM_MAP_H_

/**********************************************************************
* Function    :   CUSTOMMAP_IsMappingRequired
* Description :   This function check whether project specific mapper need
*                 to run or not for the first time. There could be cases where
*                 this function will be called. They are described below:
*                 1. NON-NDS m/w to NDS m/w migration (Both Flash and NVRAM based).
*                 2. CEPG to TLV NVRAM migration.
*
*                 In both the scenarios this method will be called from NVRAM_Init()
*                 during the boot up.
*
*                 This function is implemented differently for different projects
*                 based on the above criteria.
*
* Parameters    : void
*
* Return :
*         TRUE :- If Mapping is required
*         FALSE :- If Mapping is not required
************************************************************************/
BOOLEAN CUSTOMMAP_IsMappingRequired(void);

/*******************************************************************************
 *  Function Name : CUSTOMMAP_DoMapping
 * Description :   This function do the project specific mapper based on mapping
 *                 criteria defined by CUSTOMMAP_IsMappingRequired(). If TRUE,
 *                 this method will be called at the time of bootup from NVRAM_Init().
 *                 There could be cases where this function will be called.
 *                 They are described below:
 *                 1. NON-NDS m/w to NDS m/w migration (Both Flash and NVRAM based).
 *                 2. CEPG to TLV NVRAM migration.
 *
 *                 In both the scenarios this method will be called from NVRAM_Init()
 *                 during the boot up.
 *
 *                 This function is implemented differently for different projects
 *                 based on the above criteria.
 *
 *                 Only the required mapper structures need to be updated to NVRAM
 *                 in this function, rest other will be added by NormalBootup()
 *                 function.
 *
 *  Parameters    : _in_out_ USHORT *old_nvram_size - old nvram size which will be
 *                                                    updated after mapping.
 *
 *  Returns       : Return Ok on successful mapping else ERROR.
 *******************************************************************************/
STATUS CUSTOMMAP_DoMapping(_in_out_ USHORT *old_nvram_size);

#endif /*_CUSTOM_MAP_H_*/
#endif  /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

