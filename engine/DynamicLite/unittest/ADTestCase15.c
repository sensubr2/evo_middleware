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
 *  File Name           	:  DL_ADTestCase_15                                    				   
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
Check whether Temporary Asset Node is created
*/

DL_STATUS DL_ADTestCase_15(ULONG testcase_id)
{
	DL_STATUS status = DL_ERROR;
	DL_ASSET_LIST_NODE* new_asset_node = NULL;

	new_asset_node = DLDATABASE_CreateTempAssetNode();
	if(new_asset_node!=NULL)
		{
			DL_DBG(("Temporary assetNode created:ADTestCase15 passed"));
			DLDATABASE_DeleteAssetNode(new_asset_node);
			status=DL_OK;
		}
	else
		{
			DL_DBG(("Creation Failed"));
			status=DL_ERROR;
		}
	return status;
}
