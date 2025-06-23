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
*  Project Name        :  Girgit Manager                                      *
*  Task/Module Name    :                                                      *
*  File Name           :  binaryparser_testcase5.c                            *
*  Author              :  Praveen P Sabade                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Test to parse theme catalog                         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#include "gimtypes.h"
#include "gimutil.h"
#include "girgitconfig.h"
#include "girgitcontrol.h"
#include "memcfg.h"
#include "loaderfactory.h"
#include "gimAdapter.h"
#include "girgitparser.h"
#include "nativeunittest.h"
#include "GiMUnitTest.h"

#include "binaryparser_testcase.h"



/* Resource parser is of three types
    1: No Iteration,  resources are Color, Animation Map
    2: One Iteration, resources are Screen, Image, Animation Scheme, URL, Style
    3: Two Iteration, resources are Font, String
*/

GiM_TAG       file_handle     = 0;

/************ Parse Resource (Type Two Iteration) Font file ***************/
GiM_STATUS binaryParser_callbackHandler(_in_ E_GiM_NOTIFICATION reason,
											   _in_ ULONG user_handle,
										       _in_ ULONG payload)
{
	GiM_STATUS     status           = GiM_ERROR;	
	GIRGIT_CONTROL girgit_control   = {0};
	USHORT          test_case_status = GiM_TEST_CASE_FAIL;
	GiM_FILE_LIST_ENTRY  *file_entry = (GiM_FILE_LIST_ENTRY *)payload;

	if(file_entry != NULL)
	{
		if(user_handle != 123)
		{
			Notify_GiM_TestCase_Status(GiM_BINARY_PARSER_TEST_CASE_ID_5, test_case_status);
			return GiM_ERROR;
		}
		
		status = GIRGITPARSER_ParseControlContent(file_entry->file_data, file_entry->file_size, &girgit_control);
		//status |= girgit_control_analyser(&girgit_control);

		if(GiM_OK == status)
		{
			test_case_status = GiM_TEST_CASE_PASS;
		}
		
		GIM_FILESYSTEM_CloseFile(file_handle);
	}

	Notify_GiM_TestCase_Status(GiM_BINARY_PARSER_TEST_CASE_ID_5, test_case_status);
	return status;
}

STATUS BinaryParser_TestCase5()
{
	GiM_STATUS        status      = GiM_ERROR;
    UBYTE         file_url[]  = "file://resident_theme_catalog.bin";
	ULONG         user_handle = 123;
	USHORT        test_case_status = GiM_TEST_CASE_FAIL;

	/* Open the theme catalog bin file */
	status = GIM_FILESYSTEM_OpenFile(file_url, O_RDONLY, 0, FALSE, user_handle, binaryParser_callbackHandler, &file_handle);

	if(status == GiM_ASYNCHRONOUS)
	{
		status = 15000;
	}

	if(GiM_ERROR == status)
	{
		/* Not able to open the file / File not present */
		Notify_GiM_TestCase_Status(GiM_BINARY_PARSER_TEST_CASE_ID_5, test_case_status);
	}
	return status;
}
