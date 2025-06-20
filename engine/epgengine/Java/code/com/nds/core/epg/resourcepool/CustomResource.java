/********************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems               *
*                                                                               *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                *
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.         *
* without whose prior written permission its contents must not be published,    *
* adapted or reproduced in any form or disclosed or issued to any third party.  *
*********************************************************************************
*                                                                               *
*  Project Name				:  ResourcePool                                     *
*  Task/Module Name			:  com.nds.core.epg.resourcepool                    *
*  File Name                :  CustomResource.java                          	*
*  Author                   :  Pranay J                                          *
*  Originated               :                                                   *
*                                                                               *
*  Description              :  								                    *
*																				*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

/**
 * <CODE>CustomResource</CODE> class provides methods for accessing the Custom Resource.
 * This Resource is typically used for resource which are not generated via the EPG Designer.
 * Here the data is stored & retrieved in its original raw format.
 *
 * <p>
 * @see com.nds.core.epg.resourcepool.Resource
 * @see com.nds.core.epg.resourcepool.ResourceSchemas
 * </p>
 */

public class CustomResource extends Resource {

	public CustomResource()
	{
		this.resourcepoolSchemaID	= ResourceSchemas.RESOURCE_SCHEMA_CUSTOM;
	}
}
