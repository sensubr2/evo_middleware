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
 *  File Name           :  BookingType.java                				*
 *  Author              :  Ramaraj Bijur                                       	*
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
public interface BookingType {

	/**
	 * This field will indicate that the event is not booked. If this type has
	 * been used during booking there will be no effect.
	 */
	/* ULive00761653 - [GET_HDPVR_PDT]Highlight moves to first item in the planner after watching and navigated back to Planner.
	 In Native the vlaue for NONE is defined as 0xfffe. Hence the same should be exposed to EPG. */
	public static final int NONE = 65534;

	/**
	 * To Book the event for scheduled recording.
	 */
	public static final int SCHEDULER_RECORD = 1;

	/**
	 * To Book the Service for Manual Record booking.
	 */
	public static final int MANUAL_RECORD = 2;

	/**
	 * To Book the event for scheduled reminding.
	 */
	public static final int REMIND = 3;

	/**
	 * To Book the event for scheduled remind with autotune.
	 */
	public static final int AUTO_TUNE_REMIND = 4;

	/**
	 * To Book the series event for recording
	 */
	public static final int SERIES_RECORD = 6;

	/**
	 * To check whether the booking type of the XTVEvent was XPUSH, Read only.
	 */
	public static final int XPUSH = 7;

	/**
	* To Book the PDL session for download
	*/
	public static final int CONTENT_DOWNLOAD = 8;

      /**
	* To Book the Event for History
	*/
	public static final int BOOK_FOR_HISTORY = 9;

      /**
	* To Book the Event for Remote Booking Record
	*/
	public static final int REMOTE_BOOK_RECORD = 10;

	/**
	* To check whether the booking type of the XTVEvent was Remote Reminder
	*/
	public static final int REMOTE_BOOK_REMIND = 12;

	/**
	 * To check whether the booking type of the XTVEvent was Remote book for PDL
	 */
	public static final int REMOTE_BOOK_CONTENT_DOWNLOAD = 13;      

	/** This booking type is not exposed to EPG.
	* public static final int TRANSCODE = 14; 
	*/
	
	/**
	 * To Book for Prime Time Recording.
	 */
	public static final int PRIME_TIME = 15;

	/**
	 * To check whether the booking type of the XTVEvent was XPUSH_BDL, Read only.
	 */
	public static final int XPUSH_BDL = 18;

}

