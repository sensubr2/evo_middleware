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
*  File Name           :  binaryparser_testcase2.c                                 *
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
#include "binaryparser_testcase.h"

extern GiM_STATUS BinaryParser_TestCase_LoadFile(UBYTE *file_name, UBYTE **data, ULONG *size);

/************ Parse Control Binary file ***************/

STATUS BinaryParser_TestCase2()
{
	STATUS status = GiM_ERROR;
	UBYTE *file_data = NULL; 
	ULONG file_size = 0;
	GIRGIT_CONTROL girgit_control = {0};

	/* Load a bin file */
	
	GiM_DBG(("BinaryParser_TestCase2"));
	status = BinaryParser_TestCase_LoadFile("/a_updatectrl.bin", &file_data, &file_size);
	if ((GiM_OK == status) && (file_size > 0))
	{
		status = GIRGITPARSER_ParseControlContent(file_data, file_size, &girgit_control);
	}
	else
	{
		status = GiM_ERROR;
		/* Log printf("File not found / size 0 \n");*/
	}

	return status;
}

