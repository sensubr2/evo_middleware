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
*  File Name            :  StringResource.java			                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

/**
 * <CODE>StringResource</CODE> class provides methods for accessing the 
 * Girgit Sting Resource.
 *
 * <p>
 * @see com.nds.core.epg.resourcepool.Resource
 * </p>
 */
 
public class StringResource extends Resource {

	private String string;
	
	private String  languageCode;
	

	public StringResource()
	{
		this.string			= null;
		this.languageCode		= null;
		this.resourcepoolSchemaID   = ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_STRING;
	}   

	/**
	* To get the String data.
	*
	* @return DVBString - String data. 
	*/
	public String getString()
	{
		return this.string;		
	}
	
	/**
	* To get Lnaguage code for the string.
	*
	* @return languageCode 
	*/
	public String getLanguage()
	{
		return this.languageCode;		
	}

}
