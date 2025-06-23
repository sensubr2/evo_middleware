/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.media									*
 *  File Name           :  Asset.java                     				        *
 *  Author              :  Vijay Prakash  	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class that denotes a playable content.               *
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification                      										*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:     						$ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.media;

/**
 * This class is used to represent an asset / content to be played. Asset object
 * can be created by Application, with the meta data of the media items browsed.
 */
public class Asset {
	private String urlString = null;

	private int urlType = Asset.URL_TYPE_UNKNOWN;

	/**
	 * Unknown URL type
	 */
	final public static int URL_TYPE_UNKNOWN = 0;

	/**
	 * Represents URL of type RTSP (URLs starting with the notation <b>rtsp://</b>)
	 */
	final public static int URL_TYPE_RTSP = 1;

	/**
	 * Represents URL of type HTTP (URLs starting with the notation <b>http://</b>)
	 */
	final public static int URL_TYPE_HTTP = 2;

	/** Public constructor. This constructor should not be used by iApp */

	public Asset() {
		urlString = null;
		urlType = URL_TYPE_UNKNOWN;
	}

	/**
	 * Sets the URL String and type of URL.
	 * 
	 * @param urlString
	 *            Valid URL as string
	 * @param urlType
	 *            URL type should be URL_TYPE_HTTP.
	 */
	public void setURLString(String urlString, int urlType) {
		if (!isValidURLString(urlString, urlType)) {
			throw new IllegalArgumentException();
		}

		this.urlString = urlString.trim();
		this.urlType = urlType;
	}

	/**
	 * Returns URL string of the Asset.
	 * 
	 * @return String Asset URL string.
	 */
	public String getURLString() {
		return (this.urlString);
	}

	/**
	 * Returns URL type of the content.
	 * 
	 * @return int Asset URL type. It can be {@link #URL_TYPE_RTSP} or
	 *         {@link #URL_TYPE_HTTP}.
	 */
	public int getURLType() {
		return (this.urlType);
	}

	/**
	 * Validates the URL String.
	 * 
	 * @param urlString
	 *            Asset URL
	 * @param urlType
	 *            Asset URL type
	 * @return boolean true, if given string is a valid URL. false, otherwise.
	 */
	private boolean isValidURLString(String urlString, int urlType) {
		boolean isValid = false;

		if (urlString != null) {
			final String tempStr = urlString.trim().toLowerCase();
			if ((tempStr.compareTo("") != 0) && (urlType == URL_TYPE_HTTP)) {
				 if (tempStr.startsWith("http://") == true)
					 isValid = true;
			}
		}

		return isValid;
	}
}
