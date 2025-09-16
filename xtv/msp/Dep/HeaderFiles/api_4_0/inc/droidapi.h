/****************************Copyright (c) 2010  : NDS******************** 
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : core_droid
*  File Name           : droidapi.h
*  Author              : Daniel Rex
*  Originated          : 19/08/2010
*
*  Description         : function prototype and Macros defined for                          
*                        DROID testing for CORE.  
*
**************************************************************************/
#ifndef CORE_DROIDAPI_H
#define CORE_DROIDAPI_H

#define MAX_STRING_CHARACTERS 255

/* Describes the droid test parameters - parameter name, data type and data value */
typedef struct droid_test_param
{
	UBYTE param_name[MAX_STRING_CHARACTERS];			/* test parameter name*/
	UBYTE type;									/* Type of data value (string or integer)*/
	union
	{
		UBYTE string_value[MAX_STRING_CHARACTERS];	/* string value */
		ULONG int_value;							/* integer value */
	} droid_test_taram_value;					

} DROID_TEST_PARAM;


/****************************************************************************
*
*  Function Name : DROID_API_Execute_TestSuite
*
******************************************************************************/
/*!
*  \brief       This function calls the corresponding Core Test Suites for the
*               the testcaseID passed.
*
*  \param[in]   ULONG testcase_id, gives test case id.  
*  \param[in]   DROID_TEST_PARAM * test_data, data required for test case.
*  \param[in]   UBYTE no_of_param, number of input parameters.

*  \return      STATUS - OK, NOT_OK
* 
******************************************************************************/

STATUS DROID_API_Execute_TestSuite(ULONG testcase_id, DROID_TEST_PARAM * test_data, UBYTE no_of_param);

#endif /*CORE_DROIDAPI_H*/
