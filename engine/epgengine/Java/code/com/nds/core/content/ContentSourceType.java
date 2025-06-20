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
 *  Task/Module Name    :  com.nds.core.content   								*
 *  File Name           :  ContentSourceType.java   							*
 *  Author              :  Abhoy Goyal				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Defines interface for various types of playable media*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.content;

/**
 * <code>ContentSourceType</code> interface provides application with the
 * types of content possible.
 *
 */
public interface ContentSourceType {

	/**
	 * Content Type broadcast.
	 */
	public static final int TYPE_BROADCAST = 1;

	/**
	 * Content type PVR recorded.
	 */
	public static final int TYPE_RECORDED = 2;

	/**
	 * Content type PDL downloaded.
	 */
	public static final int TYPE_DOWNLOADED = 3;

	/**
	 * Content type PDL Asset
	 */
	public static final int TYPE_PDL = 4;

	/**
	 * Content type Video On Demand i.e. VOD Asset.
	 */
	public static final int TYPE_VOD = 5;

	/**
	 * Content Type Restart TV.
	 */
	public static final int TYPE_RESTART_TV = 6;

	/**
	 * Content Type Catchup TV
	 */
	public static final int TYPE_CATCHUP_TV = 7;

	/**
	 * Content Type DLNA content.
	 */
	public static final int TYPE_DLNA = 8;

	/**
	 * Content Type GROUP content.
	 */
	public static final int TYPE_GROUP = 9;

	/**
	 * Content Type COLLECTION.
	 */
	public static final int TYPE_COLLECTION = 10;

	/**
	 * Content Type PURCHASE History.
	 */
	public static final int TYPE_PURCHASE_HISTORY = 11;

}
