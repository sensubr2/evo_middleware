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
*  Task/Module Name     :  com.nds.core.epg.resourcepool			            *
*  File Name            :  AnimationMapResource.Java                       		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

/**
 * <CODE>AnimationMapResource</CODE> class provides methods for accessing the 
 * Girgit Animation Map Resource.
 *
 * <p>
 * @see com.nds.core.epg.resourcepool.Resource
 * </p>
 */

public class AnimationMapResource extends Resource {

	public AnimationMapResource()
	{
		this.resourcepoolSchemaID  	=   ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_ANIMATIONMAP; 
	}   
}

