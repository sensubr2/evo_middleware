
/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 1.5
*  Task/Module Name    :  Service Monitor
*  File Name           :  svmerrs.h
*  Author              :  John Wood
*  Originated          :  09/12/96 10:15:17
*
*  Description         :  Common information related to errors from SVM
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   PARSONSI  $$Date:   12 Jan 2001 15:38:06  $
*
******************************************************************************/


#ifndef SVMERRS_HEADER
#define SVMERRS_HEADER



typedef enum
	{
		STAT_VIDEO = 0,
		STAT_AUDIO = 1,
		STAT_NVRAM = 2,
		STAT_USRIO = 3,
		STAT_SCART = 4,
		STAT_DRIVE = 5,
		STAT_FRONT = 6,
        STAT_ROUTE = 7
	}	STATUS_LEVEL;

/***************************************************************
 * FUNCTION PROTOTYPES
 ***************************************************************/
STATUS ConvertHDIAPIStatus(STATUS_LEVEL stat_level,HDI_STATUS status);


#endif

































