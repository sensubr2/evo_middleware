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
#include "dpe_common.h"
#include "evaluator.h"
#include "profile_holder.h"
#include "atmlib_mpl_ca_data.h"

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

/* Data Type Definitions (All valus are in MSBF) */
#define	E_DATA_TYPE_OPERATOR		0x00	/* Operator */
#define	E_DATA_TYPE_ATTRIBUTE		0x01	/* Profile attribute */
#define	E_DATA_TYPE_USHORT			0x02	/* A 16-bit unsigned int value */
#define	E_DATA_TYPE_ULONG			0x03	/* A 32-bit unsigned int value */
#define	E_DATA_TYPE_UCHAR			0x04	/* An 8-bit unsigned int value */
#define	E_DATA_TYPE_BOOL			0x05	/* An 8-bit, 0 = False; 1=”True” */

/* Data Length by type (the length is in bytes) */
#define	E_DATA_TYPE_LEN				1
#define	E_DATA_TYPE_LEN_OPERATOR	1
#define	E_DATA_TYPE_LEN_ATTRIBUTE	2
#define	E_DATA_TYPE_LEN_USHORT		2
#define	E_DATA_TYPE_LEN_ULONG		4
#define	E_DATA_TYPE_LEN_UCHAR		1
#define	E_DATA_TYPE_LEN_BOOL		1

/* Operator data values */
#define	E_OPERATOR_FISRT				0x00
#define	E_OPERATOR_EQUALS				0x01	/* “equals” comparison */
#define	E_OPERATOR_LESS_THAN			0x02	/* “less than” comparison */
#define	E_OPERATOR_GREATER_THEN			0x03	/* “greater than” comparison */
#define	E_OPERATOR_LESS_OR_EQUALS		0x04	/* “less than or equals” comparison */
#define	E_OPERATOR_GREATER_OR_EQUALS	0x05	/* “greater than or equals” comparison */
#define	E_OPERATOR_NOT					0x06	/* “not” comparison */
#define	E_OPERATOR_NOT_EQUALS			0x07	/* “not equals” comparison */
#define	E_OPERATOR_AND					0x08	/* “AND”  comparison */
#define	E_OPERATOR_OR					0x09	/* “OR” comparison */
#define	E_OPERATOR_LAST					0x0a

#ifdef DPE_CONFIG_DEBUG_ON
	#define DPE_DEBUG_BUILD_EXP_INIT() {DpeDebugRuleExpressionLen = 0;}
	#define DPE_DEBUG_BUILD_EXP_ADD_OPER(oper) \
		{DpeDebugRuleExpressionLen += sprintf(&DpeDebugRuleExpression[DpeDebugRuleExpressionLen], "%s ", oper);}

	#define DPE_DEBUG_BUILD_EXP_ADD_NUM(num) \
		{DpeDebugRuleExpressionLen += sprintf(&DpeDebugRuleExpression[DpeDebugRuleExpressionLen], "%d ", num);}

	#define DPE_DEBUG_BUILD_EXP_ADD_ATTRIBUTE(attribute, val) \
		{DpeDebugRuleExpressionLen += sprintf(&DpeDebugRuleExpression[DpeDebugRuleExpressionLen], "A%d(%d) ", attribute, val);}

	#define DPE_DEBUG_BUILD_EXP_ADD_CA_SERVICE_ATTRIBUTE(attribute) \
		{DpeDebugRuleExpressionLen += sprintf(&DpeDebugRuleExpression[DpeDebugRuleExpressionLen], "A%d() ", attribute);}

	#define DPE_DEBUG_PRINT_EXPRESSION(is_fulfilled) \
		{DpeDebugRuleExpressionLen = (DpeDebugRuleExpressionLen>0) ? DpeDebugRuleExpressionLen - 1 : DpeDebugRuleExpressionLen;	\
		 DpeDebugRuleExpression[DpeDebugRuleExpressionLen] = '\0';	\
		 ATM_LOG_LOW_REPORT_2("Rule: [%s] %d", DpeDebugRuleExpression, is_fulfilled);}
#else
	#define DPE_DEBUG_BUILD_EXP_INIT()								((void) 0)
	#define DPE_DEBUG_BUILD_EXP_ADD_OPER(oper)						((void) 0)
	#define DPE_DEBUG_BUILD_EXP_ADD_NUM(num)						((void) 0)
	#define DPE_DEBUG_BUILD_EXP_ADD_ATTRIBUTE(attribute, val)		((void) 0)
	#define DPE_DEBUG_BUILD_EXP_ADD_CA_SERVICE_ATTRIBUTE(attribute)	((void) 0)
	#define DPE_DEBUG_PRINT_EXPRESSION(is_fulfilled)				((void) 0)
#endif /* DPE_CONFIG_DEBUG_ON */
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

#ifdef DPE_CONFIG_DEBUG_ON
	static char DpeDebugRuleExpression[1000];
	static int	DpeDebugRuleExpressionLen = 0;
#endif /* DPE_CONFIG_DEBUG_ON */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
Evaluator* Evaluator::GetInstance()
{
	static Evaluator evaluator_obj;
	return (&evaluator_obj);
}

/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS Evaluator::EvaluateRule(int		length,
								      uint8_t	*data,
									  bool		*is_fulfilled)
{
	ATM_DEBUG_DEFINE_FUNC(Evaluator::EvaluateRule)
	SYSTEM_STATUS status = DPE_STATUS_OK;
	uint32_t	res;
	int			pos = 0;

	Stack.Reset();

	if (length == 0)
	{
		ATM_LOG_LOW_REPORT_0("length = 0, return true");
		*is_fulfilled = true;
		ATM_XJMP_GO_S(length != 0);
	}

	DPE_DEBUG_BUILD_EXP_INIT();
	Rule = data;
	RuleLength = length;
	*is_fulfilled = false;

	while (pos < length)
	{
		status = this->ReadAndHandleToken(&pos);
		ATM_XERR_GO_P(status, DPE_STATUS_OK);
	}
	ATM_XERR_GO_P(Stack.IsEmpty(), false);

	status = Stack.Pop(&res);
	ATM_XERR_GO_P(status, DPE_STATUS_OK);
	ATM_XERR_GO_P(Stack.IsEmpty(), true);

	*is_fulfilled = (res == true) ? true : false;

	DPE_DEBUG_PRINT_EXPRESSION(*is_fulfilled);

	ATM_EXIT_POINT
	if (Stack.IsEmpty() == false)
	{
		ATM_LOG_ERROR_0("stack was not empty at the end of process, reset stack");
		Stack.Reset();
	}
	ATM_LOG_LOW_REPORT_3("status: 0x%x, length: %d, is_fulfilled: %d", status, length, *is_fulfilled);
	status = (status == DPE_STATUS_NOT_SUPPORTED) ? DPE_STATUS_OK : status;
	return(status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS Evaluator::ReadAndHandleToken(  int *pos)
{
	ATM_DEBUG_DEFINE_FUNC(Evaluator::ReadAndHandleToken)
	SYSTEM_STATUS status = DPE_STATUS_PARAM_ERROR;
	uint16_t	  short_num;
	uint32_t	  long_num;

	ATM_XERR_GO(*pos < RuleLength);
	status = DPE_STATUS_OK;

	switch (Rule[*pos])
	{
		case E_DATA_TYPE_OPERATOR:
			*pos += E_DATA_TYPE_LEN;
			ATM_XERR_GO( ((*pos)+E_DATA_TYPE_LEN_OPERATOR) <= RuleLength );
			status = this->ExecuteOperator(Rule[*pos]);			ATM_XERR_GO_P(status, DPE_STATUS_OK);
			*pos += E_DATA_TYPE_LEN_OPERATOR;
			break;

		case E_DATA_TYPE_ATTRIBUTE:
			*pos += E_DATA_TYPE_LEN;
			ATM_XERR_GO( ((*pos)+E_DATA_TYPE_LEN_ATTRIBUTE) <= RuleLength );
			short_num = (uint16_t)(Rule[*pos]);
			short_num = (uint16_t)(short_num << 8) + ((uint16_t)(Rule[(*pos)+1]));
			status = HandleAttributeToken(short_num);			ATM_XERR_GO_P(status, DPE_STATUS_OK);
			*pos += E_DATA_TYPE_LEN_ATTRIBUTE;
			break;

		case E_DATA_TYPE_USHORT:
			*pos += E_DATA_TYPE_LEN;
			ATM_XERR_GO( ((*pos)+E_DATA_TYPE_LEN_USHORT) <= RuleLength );
			short_num = (uint16_t)(Rule[*pos]);
			short_num = (uint16_t)(short_num << 8) + ((uint16_t)(Rule[(*pos)+1]));
			status = Stack.Push(short_num);						ATM_XERR_GO_P(status, DPE_STATUS_OK);
			*pos += E_DATA_TYPE_LEN_USHORT;

			DPE_DEBUG_BUILD_EXP_ADD_NUM(short_num);
			break;

		case E_DATA_TYPE_ULONG:
			*pos += E_DATA_TYPE_LEN;
			ATM_XERR_GO( ((*pos)+E_DATA_TYPE_LEN_ULONG) <= RuleLength );
			long_num = (uint32_t)(Rule[*pos]);
			long_num = (long_num << 8) + ((uint32_t)(Rule[(*pos)+1]));
			long_num = (long_num << 8) + ((uint32_t)(Rule[(*pos)+2]));
			long_num = (long_num << 8) + ((uint32_t)(Rule[(*pos)+3]));
			status = Stack.Push(long_num);						ATM_XERR_GO_P(status, DPE_STATUS_OK);
			*pos += E_DATA_TYPE_LEN_ULONG;

			DPE_DEBUG_BUILD_EXP_ADD_NUM(long_num);
			break;

		case E_DATA_TYPE_UCHAR:
			*pos += E_DATA_TYPE_LEN;
			ATM_XERR_GO( ((*pos)+E_DATA_TYPE_LEN_UCHAR) <= RuleLength );
			status = Stack.Push(Rule[*pos]);					ATM_XERR_GO_P(status, DPE_STATUS_OK);

			DPE_DEBUG_BUILD_EXP_ADD_NUM(Rule[*pos]);
			*pos += E_DATA_TYPE_LEN_UCHAR;
			break;

		case E_DATA_TYPE_BOOL:
			*pos += E_DATA_TYPE_LEN;
			ATM_XERR_GO( ((*pos)+E_DATA_TYPE_LEN_BOOL) <= RuleLength );
			status = Stack.Push(Rule[*pos]);					ATM_XERR_GO_P(status, DPE_STATUS_OK);

			DPE_DEBUG_BUILD_EXP_ADD_NUM(Rule[*pos]);
			*pos += E_DATA_TYPE_LEN_BOOL;
			break;

		default :
			status = DPE_STATUS_PARAM_ERROR;
			break;
	}

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS Evaluator::HandleAttributeToken(uint16_t attribute_id)
{
	ATM_DEBUG_DEFINE_FUNC(Evaluator::HandleAttributeToken)
	SYSTEM_STATUS		status;
	ProfileHolder		*profile_holder;
	DPE_ATTRIBUTE_TYPE	attribute_type;
	uint32_t			attribute_val;

	profile_holder = ProfileHolder::GetInstance();
	status = profile_holder->GetAttributeType(attribute_id, &attribute_type);
	ATM_XERR_GO((status == DPE_STATUS_OK) || (status == DPE_STATUS_ATTRIBUTE_NOT_FOUND));

	if (status == DPE_STATUS_ATTRIBUTE_NOT_FOUND)
	{
		status = Stack.Push();
		ATM_XERR_GO_P(status, DPE_STATUS_OK);
		ATM_XJMP_GO_S(0);
	}

	ATM_XERR_CHECK_RAISE((attribute_type > E_DPE_ATTRIBUTE_TYPE_ILLEGAL) &&
						 (attribute_type < E_DPE_ATTRIBUTE_TYPE_LAST),
						 status, DPE_STATUS_ERROR);

	if (attribute_type == E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID)
	{
		status = Stack.PushCA();
		ATM_XERR_GO_P(status, DPE_STATUS_OK);
		DPE_DEBUG_BUILD_EXP_ADD_CA_SERVICE_ATTRIBUTE(attribute_id);
	}
	else
	{
		status = profile_holder->GetAttributeValue(attribute_id, &attribute_val);	ATM_XERR_GO_P(status, DPE_STATUS_OK);
		status = Stack.Push(attribute_val);											ATM_XERR_GO_P(status, DPE_STATUS_OK);
		DPE_DEBUG_BUILD_EXP_ADD_ATTRIBUTE(attribute_id, attribute_val);
	}

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS Evaluator::ExecuteOperator( int oper)
{
	ATM_DEBUG_DEFINE_FUNC(Evaluator::ExecuteOperator)
	SYSTEM_STATUS		status = DPE_STATUS_PARAM_ERROR;
	bool				res;
	uint32_t			num1;
	uint32_t			num2;
	DPE_ATTRIBUTE_TYPE	type1;
	DPE_ATTRIBUTE_TYPE	type2;

	ATM_XERR_GO( (oper > E_OPERATOR_FISRT) && (oper < E_OPERATOR_LAST) );

	status = Stack.Pop(&type2, &num2);
	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	if (oper != E_OPERATOR_NOT)
	{
		status = Stack.Pop(&type1, &num1);
		ATM_XERR_GO_P(status, DPE_STATUS_OK);
	}
	else
	{
		type1 = E_DPE_ATTRIBUTE_TYPE_ILLEGAL;
		num1 = 0;
	}

	/*if attribute_id does not exist, no need to calc - sub expression will always be false*/
	if ( (type1 == E_DPE_ATTRIBUTE_TYPE_NOT_EXIST) || (type2 == E_DPE_ATTRIBUTE_TYPE_NOT_EXIST))
	{
		res = false;
		ATM_XJMP_GO_S(0);
	}

	if ( (type1 == E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID) || (type2 == E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID) )
	{
		status = CalcOperatorOnCaServiceId(&res, oper, type2, num2, type1, num1);
		/*if an error occured  in CA service ID calculation*/
		if (status != DPE_STATUS_OK)
		{
			ATM_LOG_ERROR_0("Error in CA service ID calculation. Sub exp (only) is false");
			status = DPE_STATUS_OK;
			res = false;
			ATM_XJMP_GO_S(0);
		}
	}
	else
	{
		status = CalcOperatorOnNumbers(&res, oper, num2, num1);
		ATM_XERR_GO_P(status, DPE_STATUS_OK);
	}

	ATM_EXIT_POINT

	if (status == DPE_STATUS_OK)
	{
		status = Stack.Push((uint8_t)res);
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS Evaluator::CalcOperatorOnNumbers(bool *res, int oper, uint32_t num2, uint32_t num1)
{
	ATM_DEBUG_DEFINE_FUNC(Evaluator::CalcOperatorOnNumbers)
	SYSTEM_STATUS status = DPE_STATUS_OK;

	switch (oper)
	{
		case E_OPERATOR_EQUALS:
			*res = (num1 == num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER("=");
			break;

		case E_OPERATOR_LESS_THAN:
			*res = (num1 < num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER("<");
			break;

		case E_OPERATOR_GREATER_THEN:
			*res = (num1 > num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER(">");
			break;

		case E_OPERATOR_LESS_OR_EQUALS:
			*res = (num1 <= num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER("<=");
			break;

		case E_OPERATOR_GREATER_OR_EQUALS:
			*res = (num1 >= num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER(">=");
			break;

		case E_OPERATOR_NOT:
			*res = (!num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER("!");
			break;

		case E_OPERATOR_NOT_EQUALS:
			*res = (num1 != num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER("!=");
			break;

		case E_OPERATOR_AND:
			*res = (num1 && num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER("&&");
			break;

		case E_OPERATOR_OR:
			*res = (num1 || num2) ? true : false;
			DPE_DEBUG_BUILD_EXP_ADD_OPER("||");
			break;

		default :
			ATM_LOG_ERROR_1("[%d] Illegal operator", oper);
			status = DPE_STATUS_PARAM_ERROR;
			*res = false;
			break;
	}
	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS Evaluator::CalcOperatorOnCaServiceId(bool *res, int oper, DPE_ATTRIBUTE_TYPE type2, uint32_t num2,
																		DPE_ATTRIBUTE_TYPE type1, uint32_t num1)
{
	ATM_DEBUG_DEFINE_FUNC(Evaluator::CalcOperatorOnCaServiceId)
	SYSTEM_STATUS status = DPE_STATUS_OK;
	uint32_t	  min;
	uint32_t	  max;
	bool		  is_exists;

	*res = false;
	ATM_XERR_CHECK_RAISE((type1 != E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID) || (type2 != E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID),
						  status, DPE_STATUS_ERROR);

	if (type1 == E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID)
	{
		switch (oper)
		{
			case E_OPERATOR_EQUALS:
				status = ATMLIB_MPL_CA_DATA_CheckExistsServiceId(num2, &is_exists);
				*res = is_exists;
				DPE_DEBUG_BUILD_EXP_ADD_OPER("=");
				break;

			case E_OPERATOR_LESS_THAN:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (max < num2) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER("<");
				break;

			case E_OPERATOR_GREATER_THEN:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (min > num2) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER(">");
				break;

			case E_OPERATOR_LESS_OR_EQUALS:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (max <= num2) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER("<=");
				break;

			case E_OPERATOR_GREATER_OR_EQUALS:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (min >= num2) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER(">=");
				break;

			case E_OPERATOR_NOT_EQUALS:
				status = ATMLIB_MPL_CA_DATA_CheckExistsServiceId(num2, &is_exists);
				*res = !(is_exists);
				DPE_DEBUG_BUILD_EXP_ADD_OPER("!=");
				break;

			default :
				ATM_LOG_ERROR_1("[%d] Illegal operator", oper);
				status = DPE_STATUS_PARAM_ERROR;
				*res = false;
				break;
		}	/* switch (oper) */
	} /* if (type1 == E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID) */
	else
	{
		switch (oper)
		{
			case E_OPERATOR_EQUALS:
				status = ATMLIB_MPL_CA_DATA_CheckExistsServiceId(num1, &is_exists);
				*res = is_exists;
				DPE_DEBUG_BUILD_EXP_ADD_OPER("=");
				break;

			case E_OPERATOR_LESS_THAN:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (num1 < min) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER("<");
				break;

			case E_OPERATOR_GREATER_THEN:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (num1 > max) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER(">");
				break;

			case E_OPERATOR_LESS_OR_EQUALS:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (num1 <= min) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER("<=");
				break;

			case E_OPERATOR_GREATER_OR_EQUALS:
				status = ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(&min, &max);
				*res = (num1 >= max) ? true : false;
				DPE_DEBUG_BUILD_EXP_ADD_OPER(">=");
				break;

			case E_OPERATOR_NOT_EQUALS:
				status = ATMLIB_MPL_CA_DATA_CheckExistsServiceId(num1, &is_exists);
				*res = !(is_exists);
				DPE_DEBUG_BUILD_EXP_ADD_OPER("!=");
				break;

			default :
				ATM_LOG_ERROR_1("[%d] Illegal operator", oper);
				status = DPE_STATUS_PARAM_ERROR;
				*res = false;
				break;
		}	/* switch (oper) */
	} /* else */

	status = (SYSTEM_STATUS_IS_OK(status)) ? DPE_STATUS_OK : status;
	ATM_EXIT_POINT
	return(status);
}


