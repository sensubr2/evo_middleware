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
*  File Name            :  URLResource.java				                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;


/**
 * <CODE>URLResource</CODE> class provides methods for accessing the 
 * Girgit URL Resource.
 *
 * <p>
 * @see com.nds.core.epg.resourcepool.Resource
 * </p>
 */
 
public class URLResource extends Resource {

	private String		url			= null;

	private int 		urlType		= 0;

	/* URL Types */
	public static final int URL_TYPE_HTTP			= 1;
	
	public static final int URL_TYPE_DSMCC		= 2;
	
	public static final int URL_TYPE_FFS 			= 3;


	public URLResource()
	{
		this.url					= null;
		this.resourcepoolSchemaID	= ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_URL;
	}   

	/**
	* To get the URL String.
	*
	* @return URL object.
	*/
	public String getURL()
	{
		return this.url;
	}

	/**
	* To get the URL Type.
	*
	* @return int - URL Type.
	*/
	public int getURLType()
	{
		return this.urlType;
	}
	
}

