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
*  File Name            :  FontResource.java			                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

import com.nds.core.daVinci.Font;

/**
 * <CODE>FontResource</CODE> class provides methods for accessing the 
 * Girgit Font Resource.
 *
 * <p>
 * @see com.nds.core.epg.resourcepool.Resource
 * </p>
 */

public class FontResource extends Resource {

	private String	fontFileName	= null;
	private int	fontSize			= 0;
	private int	ascent 			= 0;
	private int	descent			= 0;    


	public FontResource()
	{
		this.fontFileName			= null;
		this.fontSize				= 0;
		this.ascent				= 0;        
		this.descent				= 0;        
		this.resourcepoolSchemaID	= ResourceSchemas.RESOURCE_SCHEMA_GIRGIT_FONT;
	}   

	/**
	* To get the name of the font file.
	*
	* @return byte[] - name of the font file.
	*/
	public Font getFont()
	{
		final Font font = new Font(this.fontFileName, this.fontSize);
			
		return font;
	}

	/**
	* To get the Ascent of the font. 
	*
	* @return int - Ascent value. 
	*/
	public int getAscent()
	{
		return this.ascent;
	}    

	/**
	* To get the Descent of the font. 
	*
	* @return int - Descent value. 
	*/
	public int getDescent()
	{
		return this.descent;
	}
    
}
