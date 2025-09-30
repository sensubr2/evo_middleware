/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include "stdint.h"
#include "stdbool.h"

/* project include files */
#include "Basic.h"
#include <CUnit.h>
#include "atm_test_debug.h"
#include "atmlib_mpl_profile_message.h"
#include "atm_api.h"
#include "atm_common.h"
#include "rnc_stub.h"
#include "rnc_msg.h"
#include "rnc_cfg.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_NUM_PAMS	 10 /*wild guess*/

/* test supporting up to 20 profile ids bit-offset report */
#define MAX_BIT_OFFSET_PROFILE_ID_REPORTS 20 
#define INVALID_PROFILE_ID 0xFFFF

#define INDEX_SIZE		  4
#define INDEX_MASK		 (0x0000000fU)

typedef struct PAM_
{
	RNC_MSG_H rnc_msg_h;
	uint8_t pam_buffer[DEFAULT_MAX_PAM_SIZE];
	uint32_t pam_length;
}PAM;

typedef struct BIT_OFFSET_PROFILE_CB_INFO_
{
	void		*pCookie;
	uint16_t	profile_id;
	bool		expression_value;
	uint8_t		bit_offset_value;
	bool		last_update_mark;
}BIT_OFFSET_PROFILE_CB_INFO;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static RNC_MSG_EVENT_LISTENER_CB RncMsgCallback = NULL;
static PAM PamArray[MAX_NUM_PAMS];

static ATM_PROFILE_UPDATE_HANDLE g_BitOffsetProfileUpdateHandle;
static BIT_OFFSET_PROFILE_CB_INFO bitOffsetProfileCbInfo[MAX_BIT_OFFSET_PROFILE_ID_REPORTS];

static uint32_t NumberOfReports = 0;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void CreateRNCMsgHandle(RNC_MSG_H *rnc_msg_h, int loc);
void FindFreeCellInArray(int * i);
void FreeCellInArray(int i);
void FindCellInArray(RNC_MSG_H msg_h, int * loc);
void BitOffsetProfileUpdateCallback (uint16_t	profile_id,		
 									 bool		expression_value,
									 uint8_t	bit_offset_value,
									 bool		last_update_mark,
									 void		*pCookie);
void ResetCbInfoData(void);

		
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_Init (void)
{
	int i;
	for (i=0; i<MAX_NUM_PAMS; i++)
	{
		FreeCellInArray(i);
	}
	
	return RNC_MSG_STATUS_OK;
}
 
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_Term (void)
{
	return RNC_MSG_STATUS_OK;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
											RNC_MSG_EVENT_LISTENER_CB cb,
											uint32_t prv_data,
											RNC_MSG_EVENT_LISTENER_H *listener_h)
{

	ATM_TEST_DEBUG_DEFINE_FUNC(RNC_MSG_RegisterEventListener)

	static int i = 1;
	
	CU_ASSERT(function_id == TMS_MSG_TARGET_ID_PAM);
	RncMsgCallback = cb;
	ATM_TEST_LOG_REPORT_1("RncMsgCallback:0x%x", RncMsgCallback);
	*listener_h = i;
	i++;
	
	return RNC_MSG_STATUS_OK;
}
 
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(RNC_MSG_UnregisterEventListener)

	ATM_TEST_LOG_REPORT_0("RNC_MSG_UnregisterEventListener");

	RncMsgCallback = NULL;
	
	return RNC_MSG_STATUS_OK;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(RNC_MSG_GetBodySize)
	
	int i;
	
	FindCellInArray(msg_h, &i);
	
	*body_size = PamArray[i].pam_length;
	
	ATM_TEST_LOG_REPORT_2("RNC handle:[%d], pam size:[%d]", msg_h, *body_size);
	
	return RNC_MSG_STATUS_OK;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_CopyBodyToBuf (RNC_MSG_H msg_h, int *size ,uint8_t *buffer)
{
	int i;
	
	FindCellInArray(msg_h, &i);
		
	memcpy(buffer, PamArray[i].pam_buffer, PamArray[i].pam_length);
	
	*size = PamArray[i].pam_length;
	
	return RNC_MSG_STATUS_OK;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h)
{
	int i;
	
	FindCellInArray(msg_h, &i);
	
	FreeCellInArray(i);
	
	return RNC_MSG_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Signal information
  *
  *  @param[in] signal - The signal information.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful 
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_CFG_STAT RNC_CFG_Signal(RNC_CFG_SIGNAL signal)
{
	return RNC_CFG_STATUS_OK;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_CFG_Init (void)
{
	return RNC_MSG_STATUS_OK;
}
 
/*===========================================================================*/
RNC_MSG_STAT RNC_CFG_Term (void)
{
	return RNC_MSG_STATUS_OK;
}

/*****************************************************************************/
/***********************		test functions	 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void RNC_STUB_SendPam(uint8_t *pam_buffer, uint32_t pam_length)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(RNC_STUB_SendPam)
	
	RNC_MSG_H rnc_msg_h;
	int i;
	RNC_MSG_EVENT_TYPE event_type = E_RNC_MSG_EVENT_TYPE_NEW_MSG;
	RNC_MSG_EVENT_PAYLOAD *event_payload;
	uint32_t prv_data;
	
	FindFreeCellInArray(&i);

	CreateRNCMsgHandle(&rnc_msg_h, i);
		
    ATM_TEST_LOG_REPORT_1("RncMsgCallback:0x%x", RncMsgCallback);

        
	PamArray[i].rnc_msg_h  = rnc_msg_h;
	memcpy(PamArray[i].pam_buffer, pam_buffer, pam_length);


    ATM_TEST_LOG_REPORT_1("RncMsgCallback:0x%x", RncMsgCallback);

	PamArray[i].pam_length = pam_length;
		
    if (RncMsgCallback != NULL)
    {
	ATM_TEST_LOG_REPORT_0("Calling cb with PAM");
	RncMsgCallback(TMS_MSG_TARGET_ID_PAM,
				   PamArray[i].rnc_msg_h,
				   event_type,
				   event_payload,
				   prv_data);
    }
    else
    {
        ATM_TEST_LOG_REPORT_0("Callback is NULL");
    }
		
}
/*===========================================================================*/
void RNC_STUB_RegisterToAtmBitOffsetProfileCb(ATM_PROFILE_EXPRESSION_UPDATE_MODE mode, 
											  bool update_invalid_bit_offset)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ResetCbInfoData();

	status = ATM_API_RegisterProfileUpdateCallback(mode,/* Report True Expressions Only */
												   update_invalid_bit_offset /*report invalid bit offsets*/, 	
												   BitOffsetProfileUpdateCallback,
												   &g_BitOffsetProfileUpdateHandle,
												   NULL);
	

	CU_ASSERT(status == ATM_STATUS_OK);	
	return;
}
 
/*===========================================================================*/
void RNC_STUB_UnregisterToAtmBitOffsetProfileCb()
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = ATM_API_UnregisterProfileUpdateCallback(g_BitOffsetProfileUpdateHandle);
	ResetCbInfoData();
	g_BitOffsetProfileUpdateHandle = ATM_COMMON_HANDLE_INVALID;
	
	return;
}

/*===========================================================================*/
bool RNC_STUB_ReadProfileIdBitOffset(uint16_t profile_id, uint8_t *bit_offset_value)
{
	uint32_t i_ind = 0;
	bool rnc_status = true;

	for (i_ind=0; i_ind < MAX_BIT_OFFSET_PROFILE_ID_REPORTS; i_ind++)
	{
		if (bitOffsetProfileCbInfo[i_ind].profile_id == profile_id)
		{
			*bit_offset_value = bitOffsetProfileCbInfo[i_ind].bit_offset_value;
			break;
		}
	}
	
	if (i_ind == MAX_BIT_OFFSET_PROFILE_ID_REPORTS)
	{
		rnc_status = false;
	}

	return rnc_status;
}


/*===========================================================================*/
uint32_t RNC_STUB_GetNumberOfBitOffsetReports(void)
{
	return NumberOfReports;
}



/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

void CreateRNCMsgHandle(RNC_MSG_H *rnc_msg_h, int loc)
{
	static int handle_seq_num = 1;
	
	*rnc_msg_h = (RNC_MSG_H)((handle_seq_num << INDEX_SIZE) + loc);
	(handle_seq_num)++;
}

/*===========================================================================*/	
void FindFreeCellInArray(int * loc)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(FindFreeCellInArray)
	int i=0;
	
	while(( i < MAX_NUM_PAMS) && (PamArray[i].rnc_msg_h != RNC_MSG_H_ILLEGAL))
    {
        i++;
    }

	/*create handle based on location*/
    if (i < MAX_NUM_PAMS)
	{
		*loc = i;
    }
	else
	{
		ATM_TEST_LOG_REPORT_1("Increase MAX_NUM_PAMS value", MAX_NUM_PAMS);
		CU_ASSERT(0);
	}
}

/*===========================================================================*/
void FreeCellInArray(int i)
{
	PamArray[i].rnc_msg_h  = RNC_MSG_H_ILLEGAL;
	memset(PamArray[i].pam_buffer, 0, DEFAULT_MAX_PAM_SIZE);
	PamArray[i].pam_length = 0;
}

/*===========================================================================*/
void FindCellInArray(RNC_MSG_H msg_h, int *loc)
{
	*loc = msg_h & INDEX_MASK;
	CU_ASSERT(*loc < MAX_NUM_PAMS);		
}

/*===========================================================================*/
void BitOffsetProfileUpdateCallback (uint16_t	profile_id,		
 									 bool		expression_value,
									 uint8_t	bit_offset_value,
									 bool		last_update_mark,
									 void		*pCookie)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(BitOffsetProfileUpdateCallback)
	uint32_t i_ind = 0;
	static bool resetCbInfoOnNextCb = true;

	if (last_update_mark == true)
	{
		/* Last Update Report Marker Bit is Set */
		CU_ASSERT(profile_id == INVALID_PROFILE_ID);
		resetCbInfoOnNextCb = true;
	}
	else
	{
		if (resetCbInfoOnNextCb == true)
		{
			/* First Update Report */
			ResetCbInfoData();
			resetCbInfoOnNextCb = false;
		}

		for (i_ind=0; i_ind < MAX_BIT_OFFSET_PROFILE_ID_REPORTS; i_ind++)
		{
			if (bitOffsetProfileCbInfo[i_ind].profile_id == INVALID_PROFILE_ID)
			{
				bitOffsetProfileCbInfo[i_ind].profile_id = profile_id;
				bitOffsetProfileCbInfo[i_ind].expression_value = expression_value;
				bitOffsetProfileCbInfo[i_ind].bit_offset_value = bit_offset_value;
				bitOffsetProfileCbInfo[i_ind].last_update_mark = last_update_mark;
				bitOffsetProfileCbInfo[i_ind].pCookie = pCookie;
				NumberOfReports++;
				break;
			}
		}

		if (i_ind == MAX_BIT_OFFSET_PROFILE_ID_REPORTS)
		{
			ATM_TEST_LOG_REPORT_1("Increase MAX_BIT_OFFSET_PROFILE_ID_REPORTS value", MAX_BIT_OFFSET_PROFILE_ID_REPORTS);
			CU_ASSERT(0);
		}
	}
}

void ResetCbInfoData(void)
{
	uint32_t i_ind = 0;

	NumberOfReports = 0;

	for (i_ind=0; i_ind < MAX_BIT_OFFSET_PROFILE_ID_REPORTS; i_ind++)
	{
		bitOffsetProfileCbInfo[i_ind].profile_id = INVALID_PROFILE_ID;
		bitOffsetProfileCbInfo[i_ind].expression_value = false;
		bitOffsetProfileCbInfo[i_ind].bit_offset_value = 0xFF;
		bitOffsetProfileCbInfo[i_ind].last_update_mark = false;
		bitOffsetProfileCbInfo[i_ind].pCookie = NULL;
	}
}
