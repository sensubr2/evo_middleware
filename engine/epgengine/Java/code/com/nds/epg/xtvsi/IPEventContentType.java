/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  IPEventContentType.java                  			*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various IP event content type.*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * <p>
 * <code>IPEventContentType</code> is an interface represents the IP event
 * content type.
 * </p>
 * 
 * <p>
 * <code>IPEventContentType</code> interface provides the IP event content
 * type constants for the events or assets that are available on the server.
 * content type could be trailers,marketing video etc.
 * 
 * IPEvent have API's to extract the information from OIG about Content type (it
 * can be trailor or movie or marketing video etc). IPEventContentType can be
 * used to set the content type filed with IPEvent.
 * </p>
 */

public interface IPEventContentType {

	/**
	 * IP event content type movie.
	 */
	public static final int CONTENT_TYPE_MOVIE = 1;

	/**
	 * IP event content type trailers.
	 */
	public static final int CONTENT_TYPE_TRAILERS = 2;

	/**
	 * IP event content type marketing video.
	 */
	public static final int CONTENT_TYPE_MARKETING_VIDEO = 3;
	
	/**
	 * IP event content type help video.
	 */
	public static final int CONTENT_TYPE_HELP_VIDEO = 4;
}
