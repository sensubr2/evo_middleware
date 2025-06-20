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
 *  File Name           	:  DL_ADTestCase_13                                    				   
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
Try getting campaign if the database is NULL
*/

DL_STATUS DL_ADTestCase_13(ULONG testcase_id)
{
	DL_CAMPAIGN_LIST_NODE* new_campaign_node = NULL;
	DL_STATUS status = DL_ERROR;
	DL_CAMPAIGN* new_getnode = NULL;

	if(new_campaign_node==NULL)
		{
			new_getnode = DLDATABASE_GetCampaignFromCampaignDatabase(105);
			if(new_getnode==NULL)
				{
  					DL_DBG(("Not Getting CampaignNode: ADTestCase13 Passed"));
					status=DL_OK;
				}
			else
				{
					status=DL_ERROR;
					DL_DBG(("Getting CampaignNode: Failed"));
				}
		}
	else
		{
			status=DL_ERROR;
			DL_DBG(("Error"));
		}
	return status;
}


	

