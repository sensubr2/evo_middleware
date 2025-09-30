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
#include <string.h>

/* project include files */
#include "ev_stack.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef __cplusplus
extern          "C" {
#endif
ATM_DEFINE_LOGGING_ID
#ifdef __cplusplus
}
#endif

#define	E_VAL_TYPE_XUCHAR		0x01	
#define	E_VAL_TYPE_XUSHORT		0x02	
#define	E_VAL_TYPE_XULONG		0x03
#define	E_VAL_TYPE_CA_S_ID		0x04
#define	E_VAL_TYPE_NONE			0x05

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void EvStack::Reset(void)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Reset)
	ATM_LOG_LOW_REPORT_1("Reset the stack, old Pos = %d", Pos);
	Pos = 0U;
}

/*===========================================================================*/
bool	EvStack::IsEmpty(void)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::IsEmpty)
	bool ret;

	ret = (Pos == 0U) ? true : false;
	return(ret);
}

/*===========================================================================*/
SYSTEM_STATUS EvStack::Push(void)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Push)
	SYSTEM_STATUS status = DPE_STATUS_ERROR;

	ATM_XERR_GO((Pos + 1U) < MAX_STACK_SIZE);
	status = DPE_STATUS_OK;
	Data[Pos] =	E_VAL_TYPE_NONE;
	Pos++;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS EvStack::Push(uint8_t val)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Push)
	SYSTEM_STATUS status = DPE_STATUS_ERROR;

	ATM_XERR_GO((Pos + sizeof(val) + 1) < MAX_STACK_SIZE);
	status = DPE_STATUS_OK;

	memcpy(&Data[Pos], &val, sizeof(val));
	Pos += sizeof(val);
	Data[Pos] =	E_VAL_TYPE_XUCHAR;
	Pos++;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS EvStack::Push( uint16_t val)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Push)
	SYSTEM_STATUS status = DPE_STATUS_ERROR;

	ATM_XERR_GO((Pos + sizeof(val) + 1) < MAX_STACK_SIZE);
	status = DPE_STATUS_OK;

	memcpy(&Data[Pos], &val, sizeof(val));
	Pos += sizeof(val);
	Data[Pos] =	E_VAL_TYPE_XUSHORT;
	Pos++;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS EvStack::Push(uint32_t val)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Push)
	SYSTEM_STATUS status = DPE_STATUS_ERROR;

	ATM_XERR_GO((Pos + sizeof(val) + 1) < MAX_STACK_SIZE);
	status = DPE_STATUS_OK;

	memcpy(&Data[Pos], &val, sizeof(val));
	Pos += sizeof(val);
	Data[Pos] =	E_VAL_TYPE_XULONG;
	Pos++;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS EvStack::PushCA(void)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Push)
	SYSTEM_STATUS status = DPE_STATUS_ERROR;

	ATM_XERR_GO((Pos + 1) < MAX_STACK_SIZE);
	status = DPE_STATUS_OK;
	Data[Pos] =	E_VAL_TYPE_CA_S_ID;
	Pos++;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS EvStack::Pop(uint32_t *num)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Pop)
	DPE_ATTRIBUTE_TYPE	type;
	SYSTEM_STATUS		status;

	status = this->Pop(&type, num);
	if ( (status == DPE_STATUS_OK) && (type == E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID) )
	{	
		ATM_LOG_ERROR_1("[%d] Type not a num", type);
		status = DPE_STATUS_PARAM_ERROR;
	}
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS EvStack::Pop(DPE_ATTRIBUTE_TYPE *type, uint32_t *val)
{
	ATM_DEBUG_DEFINE_FUNC(EvStack::Pop)
	SYSTEM_STATUS status = DPE_STATUS_ERROR;
	uint16_t temp;

	ATM_XERR_GO(Pos > 0U);
	Pos--;

	switch (Data[Pos])
	{
		case E_VAL_TYPE_XUCHAR:
			*type = E_DPE_ATTRIBUTE_TYPE_UCHAR;
			Pos--;
			ATM_XERR_GO(Pos >= 0U);
			*val = (uint32_t)((uint8_t)Data[Pos]);
			break;

		case E_VAL_TYPE_XUSHORT:
			*type = E_DPE_ATTRIBUTE_TYPE_USHORT;
			Pos -= sizeof(uint16_t);
			ATM_XERR_GO(Pos >= 0U);
			memcpy(&temp, &Data[Pos], sizeof(uint16_t));
			*val = (uint32_t)temp;
			break;

		case E_VAL_TYPE_XULONG:
			*type = E_DPE_ATTRIBUTE_TYPE_ULONG;
			Pos -= sizeof(uint32_t);
			ATM_XERR_GO(Pos >= 0U);
			memcpy(val, &Data[Pos], sizeof(uint32_t));
			break;

		case E_VAL_TYPE_CA_S_ID:
			*type = E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID;
			*val = 0;
			break;
			
		case E_VAL_TYPE_NONE:
			*type = E_DPE_ATTRIBUTE_TYPE_NOT_EXIST;
			*val = 0;
			break;
			
		default :
			ATM_LOG_ERROR_1("[%d] Undefined", Data[Pos]);
			status = DPE_STATUS_PARAM_ERROR;
			ATM_XERR_GO_P(status, DPE_STATUS_OK);
			break;
	}
	status = DPE_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}




