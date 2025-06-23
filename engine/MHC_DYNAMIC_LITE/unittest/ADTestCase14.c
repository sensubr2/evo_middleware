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
 *  File Name           	:  DL_ADTestCase_14                                    				   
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
Check if campaign node is removed from database
*/

DL_STATUS DL_ADTestCase_14(ULONG testcase_id)
{
	DL_CAMPAIGN_LIST_NODE* new_campaign_node = NULL;
	DL_STATUS status = DL_ERROR;
	DL_CAMPAIGN* new_getnode_create = NULL;
	DL_CAMPAIGN* new_getnode = NULL;
	DL_CAMPAIGN_LIST_NODE* new_campaign = NULL;

	if(new_campaign_node==NULL)
		{
			DL_DBG(("CreateTempCampaignNode"));
			new_campaign = DLDATABASE_CreateTempCampaignNode();
			if(new_campaign!=NULL)
				{
					new_campaign->campaign.campaign_id = 120;
					new_getnode_create = DLDATABASE_GetCampaignFromCampaignDatabase(new_campaign->campaign.campaign_id);
					if((new_getnode_create!=new_campaign)&&(new_getnode_create==NULL))
						{
							DLDATABASE_AddCampaignNodeToCampaignDatabase(new_campaign);
							if(new_campaign!=NULL)
		  						{
		  							DLDATABASE_RemoveCampaignNodeFromCampaignDatabase(&new_campaign);
									if(new_campaign==NULL)
										{
											new_getnode = DLDATABASE_GetCampaignFromCampaignDatabase(&new_campaign);
											if(new_getnode==NULL)
												{
				  									DL_DBG(("NewNode removed: ADTestCase14 Passed"));
													status=DL_OK;
												}
											else
												{
													status=DL_ERROR;
													DL_DBG(("Not removing CampaignNode: Failed"));
												}
										}
									else
										{
											status=DL_ERROR;
											DL_DBG(("Not removing CampaignNode: Failed"));
										}
		  						}
		 					else 
		  						{
		  							status=DL_ERROR;
									DL_DBG(("Node Not added: Failed"));
		  						}  
						}
					else
						{
							status=DL_ERROR;
							DL_DBG(("Node Not added: Failed"));
						}
				}
			else
				{
					status=DL_ERROR;
					DL_DBG(("Node Not created: Failed"));
				}
			}
		else
			{
				status=DL_ERROR;
				DL_DBG(("Error CreateTempCampaignNode"));
			}
	return status;
}

	

