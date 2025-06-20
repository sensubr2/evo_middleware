/******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             					                                                                                								    *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       				   
 * without whose prior written permission its contents must not be published,  				   
 * adapted or reproduced in any form or disclosed or issued to any third party.			    
 *******************************************************************************
 *                                                                             								   
 *  Project Name        	:  Dynamic_lite                                            						   
 *  Task/Module Name  :  AD			                        				   
 *  File Name           	:  DL_ADTestCase_2                                    				   
 *  Author             	:  vijayra                                        							   
 *  Originated          	:                                              								   
 *  Description         	:                                                      							   
 *                                                                           									   
 *****************************************************************************/

#include "type.h"
#include "apitype.h"

#include "dltypes.h"
#include "dlparser.h"
#include "dlunittest.h"

/*
Check for invalid file data
*/

DL_STATUS DL_ADTestCase_2(ULONG testcase_id)
{		
	ULONG file_Size;
	UBYTE *buffer;
	DL_STATUS status = DL_ERROR;
	
	buffer = FLASHFILE_FileHandle("adt_fail.bin",&file_Size);	
	if(buffer!= NULL)
	{
		status = DLPARSER_ProcessTargetProfileModule(buffer,file_Size);
		if(status==DL_OK)
		{			
			DL_DBG(("File data is valid:ADTestCase2 Failed"));	
			status=DL_ERROR;
		}
		else
		{			
			DL_DBG(("ADTestCase2: Passed"));
			status=DL_OK;
		}		
	}
	else
	{
		DL_DBG(("Buffer is NULL"));
		status=DL_ERROR;
	}
	return status;	
}


