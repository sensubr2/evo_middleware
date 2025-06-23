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
 *  File Name           :  MediaInfo.java 										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represent the media information.			*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.media;

/**
*<p>
* Media info contain type of media
*{'R' - related media , 'P' - presentation media},
* URI for media and media sub type{0 – RFU,1 – Poster,	2 – Trailer, 3 - Thumbnail}.
*</p>
**/

public class MediaInfo extends Media {
	// Type of media
	// 'R' - related media
	// 'P' - presentation media
	private byte type;

	// Media URI
	private String uri;

	// Media sub type
	// 0 - RFU
	// 1 - Poster
	// 2 - Trailer
	// 3 - Thumbnail
	// ....
	private int subType;

	// MIME type of media
	private String mimeType;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	MediaInfo() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * <p>
	 * Gets the MIME type of Media
	 * </p>
	 * 
	 * @return mime type
	 */
	public String getMimeType() {
		return mimeType;
	}

	/**
	 * <p>
	 * Sets the MIME type of media
	 * </p>
	 * 
	 * @param mimeType
	 */
	void setMimeType(String mimeType) {
		this.mimeType = mimeType;
	}

	/**
	 * <p>
	 * Returns sub type of media.
	 * </p>
	 * 
	 * @return sub type
	 */
	public int getSubType() {
		return subType;
	}

	/**
	 * <p>
	 * Sets the sub type of media.
	 * </p>
	 * 0 - RFU <br>
	 * 1 - Poster<br>
	 * 2 - Trailer<br>
	 * 3 - Thumbnail<br>
	 * 
	 * @param subType
	 */
	void setSubType(int subType) {
		this.subType = subType;
	}

	/**
	 * Returns the type of media
	 * 
	 * @return
	 */
	public byte getType() {
		return type;
	}

	/**
	 * <p>
	 * Sets the type of media
	 * </p>
	 * 
	 * 'R' - Related media<br>
	 * 'P' - Presentation media<br>
	 * 
	 * @param type
	 */
	void setType(byte type) {
		this.type = type;
	}

	/**
	 * <p>
	 * Returns media URI
	 * </p>
	 * 
	 * @return media URI
	 */
	public String getURI() {
		return uri;
	}

	/**
	 * <p>
	 * Sets media URI
	 * </p>
	 * 
	 * @param uri
	 */
	void setURI(String uri) {
		this.uri = uri;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
