/*******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig.Media								*
 *  File Name           :  MediaDesc.java 										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class holds the Asset media description of 		* 	
 *  						an asset.											*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.media;

/**
 * This class holds the Asset media description of an Asset.
 * 
 */
public final class MediaDesc extends Media {
	private String promotionalText;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	public MediaDesc() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * Returns promotional text of Asset Media
	 * 
	 * @return Promotional text
	 */
	public String getPromotionalText() {
		return promotionalText;
	}

	/**
	 * Sets the promotional text of Asset Media
	 * 
	 * @param promotionalText
	 */
	void setPromotionalText(String promotionalText) {
		this.promotionalText = promotionalText;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
