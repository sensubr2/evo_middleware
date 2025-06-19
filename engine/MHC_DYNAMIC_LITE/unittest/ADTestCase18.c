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
 *  File Name           	:  DL_ADTestCase_18                                    				   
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
Try getting AssetNode by giving invalid Asset id
*/

DL_STATUS DL_ADTestCase_18(ULONG testcase_id)
{
	DL_STATUS status = DL_ERROR;
	DL_ASSET_LIST_NODE* new_asset_node = NULL;
	DL_ASSET_LIST_NODE* new_asset= NULL;
	DL_ASSET* new_getasset= NULL;

	if(new_asset_node==NULL)
		{
			DL_DBG(("CreateTempCampaignNode"));
			new_asset = DLDATABASE_CreateTempAssetNode();	
			if(new_asset!=NULL)
				{
					new_asset->asset.asset_type=DL_ASSET_TYPE_TEXT;
					new_asset->asset.asset_id=101;
					DLDATABASE_AddAssetNodeToAssetDatabase(&new_asset);
					if(new_asset!=NULL)
  						{
  							new_getasset = DLDATABASE_GetAssetFromAssetDatabase(DL_ASSET_TYPE_TEXT,0);
							if(new_getasset == NULL)
								{
		  							DL_DBG(("AssetNode not found: ADTestCase18 Passed"));
									status=DL_OK;
								}
							else
								{
									status=DL_ERROR;
									DL_DBG(("Getting AssetNode: Failed"));
								}							
  						}
		 			else 
  						{
  							status=DL_ERROR;
							DL_DBG(("AssetNode Not added: Failed"));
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
			DL_DBG(("Error CreateTempAssetNode"));
		}
	return status;
}