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
 *  File Name           	:  DL_ADTestCase_20                                    				   
 *  Author             	:  vijayra                                        							   
 *  Originated          	:                                              								   
 *  Description         	:                                                      							   
 *                                                                           									   
 *****************************************************************************/

#include "type.h"
#include "apitype.h"

#include "dltypes.h"
#include "dlparser.h"
#include "dldatabase.h"
#include "dlunittest.h"

/*
Check for adding of profile to Database with invalid profileid
*/

DL_STATUS DL_ADTestCase_20(ULONG testcase_id)
{
	USHORT profileid = 1;
	DL_STATUS dlstatus = DL_ERROR;
	BOOLEAN is_valid = FALSE;
	dlstatus=DLDATABASE_AddProfileToDatabase(profileid);
	if(dlstatus==DL_OK)
	{
		DL_DBG(("Profile added successfully to database"));
		is_valid = DLDATABASE_IsProfileApplicable(0);
		if(is_valid==TRUE)
		{	
			dlstatus=DL_ERROR;
			DL_DBG(("Invalid profile: failed"));			
		}
		else
		{
			DL_DBG(("Profile added to db is valid one: ADTestCase20 passed"));
			dlstatus=DL_OK;
		}
	}
	else
	{
		dlstatus=DL_ERROR;
		DL_DBG(("Error adding profile: Failed"));
	}
	return dlstatus;
}
