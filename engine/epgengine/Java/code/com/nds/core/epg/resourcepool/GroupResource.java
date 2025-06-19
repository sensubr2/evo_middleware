/********************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             	*
*                                                                             	*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       	*
* without whose prior written permission its contents must not be published,  	*
* adapted or reproduced in any form or disclosed or issued to any third party.	*
*********************************************************************************
*                                                                             	*
*  Project Name         :  ResourcePool                                       	*
*  Task/Module Name     :  com.nds.core.epg.resourcepool                       	*
*  File Name            :  GroupResource.java			                 		*
*  Author               :  Pranay J                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

/**
 * <CODE>PopupConfigResource</CODE> class provides methods for accessing the 
 * Girgit Group Resource.
 *
 * <p>
 * @see com.nds.core.epg.resourcepool.Resource
 * </p>
 */
 
public class GroupResource extends Resource {

	public GroupResource()
	{
		this.resourcepoolSchemaID	=   ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_GROUP;
	}   
}


