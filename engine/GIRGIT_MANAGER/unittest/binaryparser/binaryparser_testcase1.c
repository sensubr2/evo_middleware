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
*  Task/Module Name    :                                      *
*  File Name           :  binaryparser_testcase1.c                                 *
*  Author              :  Prithvi R                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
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

extern GiM_STATUS BinaryParser_TestCase_LoadFile(UBYTE *file_name, UBYTE **data, ULONG *size);

/************ Parse Config Binary file ***************/

STATUS BinaryParser_TestCase1()
{
	STATUS status = GiM_ERROR;
	UBYTE *file_data = NULL; 
	ULONG file_size = 0;
	GIRGIT_CONFIG girgit_config = {0};
    USHORT test_case_status = GiM_TEST_CASE_FAIL;

	/* Load a bin file */

	GiM_DBG(("BinaryParser_TestCase1"));
	status = BinaryParser_TestCase_LoadFile("/EPGUpdate_base.bin", &file_data, &file_size);
	if ((GiM_OK == status) && (file_size > 0))
	{
		status = GIRGITPARSER_ParseConfigContent(file_data, file_size, &girgit_config);
		GiM_DBG(("GIRGITPARSER_ParseConfigContent:: Status = 0x%x",status));
	}
	else
	{
		status = GiM_ERROR;
		/* Log printf(" File not found / size 0 \n");*/
	}

    if(GiM_OK == status)
	{
		test_case_status = GiM_TEST_CASE_PASS;
	}
	
	GiM_DBG(("Testcase Status = 0x%x",test_case_status));
    Notify_GiM_TestCase_Status(GiM_BINARY_PARSER_TEST_CASE_ID_1, test_case_status);
	return status;
}

