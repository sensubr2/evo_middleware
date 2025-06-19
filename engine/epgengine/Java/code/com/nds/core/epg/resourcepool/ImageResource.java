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
*  File Name            :  ImageResource.java			                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

/**
 * <CODE>ImageResource</CODE> class provides methods for accessing the 
 * Girgit Image Resource.
 *
 * <p>
 * @see com.nds.core.epg.resourcepool.Resource
 * </p>
 */

public class ImageResource extends Resource {

	private int	cachePriority;
	
	private int	imageType;

	private int	mirrorType;
	
	private int	palleteSource;	
	
	public ImageResource()
	{		     
		this.cachePriority = 0;
		this.imageType = 0;
		this.mirrorType = ResourcePool.IMAGE_MIRROR_TYPE_NO_MIRROR;
		this.palleteSource = 0;
		this.resourcepoolSchemaID	= 	ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_IMAGE;
	}   

	/**
	* To get the Image type.
	*
	* @return int - Image type ( JPEG, PNG, IFrame.. etc ).
	*
	* NOTE: Return type will change once the codes have been decided.
	*/
	public int getImageType()
	{
		return this.imageType;
	}    

	public int getImageCachePriority()
	{
		return this.cachePriority;
	}

	public int getMirrorType()
	{
		return this.mirrorType;
	}    

	public int getPalleteSource()
	{
		return this.palleteSource;
	} 

}
