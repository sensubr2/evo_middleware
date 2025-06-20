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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  DownloadStatus.java	                				*
 *  Author              :  Latish Gianchandani                                	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:30  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface provides the Booking types.
 */
public interface DownloadStatus {

	/**
	 * This field will indicate that the event download status is invalid.
	 */
	public static final int ILLEGAL = 0;

	/**
	 * This field will indicate that the event is yet to be downloaded.
	 */
	public static final int TO_DOWNLOAD = 1;

	/**
	 * This field indicates that the event download is starting now.
	 */
	public static final int STARTING_DOWNLOAD = 2;

	/**
	 * This field indicates that the event is currently downloading.
	 */
	public static final int DOWNLOADING = 3;

	/**
	 * This field indicates that the event download is ending.
	 */
	public static final int ENDING_DOWNLOAD = 4;

	/**
	 * This field indicates that the event download has ended.
	 */
	public static final int ENDED = 5;

	/**
	 * This field indicates that the event download is suspended.
	 */
	public static final int SUSPENDED = 6;
}

