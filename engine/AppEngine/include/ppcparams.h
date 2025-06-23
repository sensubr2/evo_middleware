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
*  Task/Module Name    :  System utilities                                    *
*  File Name           :  ppcparams.h                                           *
*  Author              : Kirti Kitekar                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   KirtiK  $$Date:   21st April 2008  $ *
*                                                                             *
******************************************************************************/

#ifndef _PPCPARAMS_H_
#define _PPCPARAMS_H_

#define PPC_PARAMS_DATA_LENGTH	(25)

#define PPC_TARGET_SET1 		(0x01)
#define PPC_TARGET_SET2 		(0x10)
#define PPC_TARGET_SAME_SETS 	(0xFF)
#define PPC_TARGET_DIFF_SETS 	(0x11)
#define PPC_PARAMS_SET_ONE	(0)
#define PPC_PARAMS_SET_TWO	(1)
#define PPC_DURATION_SIZE		(4)


typedef struct _PPC_DATA_TO_EPG
{
	UBYTE desriptor_tag;
	UBYTE desriptor_length;
	UBYTE sub_action_type;
	UBYTE data_length;
	UBYTE action_type;
	UBYTE params_data_len;
	UBYTE params_data[PPC_PARAMS_DATA_LENGTH];
}PPC_DATA_TO_EPG;

typedef enum _PPC_CONFIG_INTEPRETATION_TYPE
{
    PPC_CONFIG_IN_DURATION        = 0,
    PPC_CONFIG_IN_PERCENTAGE      = 1,
    PPC_CONFIG_NONE
}PPC_CONFIG_INTEPRETATION_TYPE;

typedef struct _PPC_CONFIG_FOR_PURCHASE
{
    PPC_CONFIG_INTEPRETATION_TYPE ppc_type;   
    CLIENT_PPCCONFIG_CONTROL ppc_config;
}PPC_CONFIG_FOR_PURCHASE;

STATUS
	ChangeEndian(UBYTE *data);

STATUS
    	PPCParams_HandlerRawDataMessage(void* payload);

STATUS
	PPCPARAMS_UpdatePPCParams(PPC_DATA_TO_EPG* raw_data_to_epg_pl);

#endif

