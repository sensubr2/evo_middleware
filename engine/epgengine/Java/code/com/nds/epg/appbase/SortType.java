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
 *  File Name           :  SortType.java             						*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Xtv SI module		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 08:55:58  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.appbase;

/**
 * Interface provides the Sort types values in getting the event list.
 */
public interface SortType {

	/**
	 * If any specific order is not required.
	 */
	public static final int NONE = 0;

	/**
	 * 
	 * Sort by event according to event schedule start time.
	 */
	public static final int EVENT_START_TIME = 1;

	/**
	 * Sort by event name alphabetical order.
	 */
	public static final int EVENT_NAME = 2;
	/**
	 * Sort by Purchase date.
	 * {@link com.nds.epg.xtvsi.XTVManager#getHistoryInfotList} Presently this
	 * sort type is supported by History Info List only.
	 */
	public static final int EVENT_PURCHASE_DATE = 3;
	/**
	 * Sort by event according to event schedule start time in descending order.
	 */
	public static final int EVENT_START_TIME_REVERSE = 4;

	/**
	 * Sort events according to schedule start time of broadcast event and
	 * download end time for PDL event
	 */
	public static final int EVENT_START_TIME_DOWNLOADED_BY_END_TIME = 5;

	/**
	 * This sort will put the downloaded assets first in the list, then the
	 * failed assets. When comparing two downloaded assets or two failed assets,
	 * the booking time will be the considered.
	 */
	public static final int EVENT_DOWNLOADED_FIRST = 6;

	/**
	 * Sort events according to event expiration time.
	 */
	public static final int EVENT_EXPIRATION_TIME = 7;

	/**
	 * Sort by Purchase Date Latest First.
	 * {@link com.nds.epg.xtvsi.XTVManager#getHistoryInfotList} Presently this
	 * sort type is supported by History Info List only.
	 */
	public static final int EVENT_PURCHASE_DATE_REVERSE = 8;

	/**
	 * Sort the events according to schedule start time of broadcast event and
	 * download end time for PDL event and give it in the descending order. So,
	 * latest download completed events will be in first.
	 */
	public static final int EVENT_DOWNLOADED_BY_END_TIME_DESCENDING = 9;
}
