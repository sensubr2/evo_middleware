/****************************************************************************
 *  Copyright (c) 2005-2009, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hdica_impl.h $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/M3_NDS_HDI4/5 $
 *  $brcm_Date: 9/8/09 8:13a $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/ca/hdica_impl.h $
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/5   9/8/09 8:13a agadre
 * CSP250975: Change BCMCA_GetIcamModuleInfo so that the module info is
 * returned correctly.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/4   5/14/09 10:21a agadre
 * CSP229982: Handle the case in XHDICA_GetChipProperties where we have
 * not opened the xconnection for the HW module id being supplied.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/3   5/1/09 10:03a agadre
 * CSP227523: Compile the HDI CA driver such the HDI driver library used
 * during testing is the same that is used to link with a real
 * application.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   4/29/09 3:55p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/M3_NDS_HDI4/1   11/12/08 1:00p agadre
 * CSP180387: HDI CA implementation that uses the NEXUS ICAM Driver.
 * 
 * cnovak_97454_NDS_HDI4/1   9/17/07 11:55p cnovak
 * CSP114793:
 * 
 ***************************************************************************/

#ifndef _HDICA_IMPLEMENTATION_
#define _HDICA_IMPLEMENTATION_

#include "type.h"
#include "hditype.h"
#include "nexus_icam.h"

/****************************************************************************
****************************************************************************/
HDI_STATUS BCMCA_Init(void);
NEXUS_IcamHandle BCMCA_GetIcamHandle();
NEXUS_IcamChannelHandle BCMCA_GetIcamChannelHandle(uint32_t channelNumber);
NEXUS_IcamChannelHandle BCMCA_GetIcamChannelHandleForSession(uint32_t sessionID);
void BCMCA_DisableAllFilters(uint32_t sessionID);

void BCMCA_SetHighSpeedData(uint32_t sessionID, uint8_t	highSpeedDataEnable, 
							uint8_t	maximumNumberOfBuffers);
CA_MODULE_TYPE * BCMCA_GetIcamModuleInfo(uint32_t icamChannelNumber);
void BCMCA_EnableEmmTest660Count();
void BCMCA_DisableEmmTest660Count();
void BCMCA_SetEmmTest660Count(uint32_t val);
uint32_t BCMCA_GetEmmTest660Count();
void BCMCA_OpenXconnection
	(
	uint32_t 	sessionID,
	uint32_t	inputBand,
	uint32_t	parserBand,
	uint32_t	icamBand,
	uint8_t		connectionType
		);
void BCMCA_CloseXconnection
	(
	uint32_t 	sessionID
		);




#endif


