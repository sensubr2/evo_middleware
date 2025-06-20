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
 *  File Name           	:  DL_ADTestCase_10                                    				   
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
Check whether Temporary campaign Node is created
*/

DL_STATUS DL_ADTestCase_10(ULONG testcase_id)
{
	DL_STATUS status = DL_ERROR;
    DL_CAMPAIGN_LIST_NODE* new_campaign = NULL;

	new_campaign=DLDATABASE_CreateTempCampaignNode();
	if(new_campaign!=NULL)
	{
		DL_DBG(("NewNode created: ADTestCase10 Passed"));
		DLDATABASE_DeleteCampaignNode(&new_campaign);
		status=DL_OK;
	}
    else 
	{
		status=DL_ERROR;
		DL_DBG(("Node Not created: Failed"));
	}  
	return status;
}

