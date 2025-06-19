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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi									*
 *  File Name           :  iSortType.java             						*
 *  Author              :                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to for sorting option of iXTV events		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 08:55:58  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
/**
 * Inerface provides the Sort types values in getting the event list.
 */
public interface ISortType {

	/**
	 * If any specific order is not required.
	 */
	public static final int NONE = 0;

	/**
	 *
	 * Sort the event list according to the event schedule start time in ascending order .
	 */
	public static final int EVENT_START_TIME = 1;

	/**
	 * Sort the event list according to the event name in alphabetical order.
	 */
	public static final int EVENT_NAME = 2;
 	/**
	 * Sort the event list according to the Purchase date.
	 */
	public static final int EVENT_PURCHASE_DATE = 3;
      /**
	 * Sort the event list according to the event schedule start time in descending order.
	 */
	public static final int EVENT_START_TIME_REVERSE = 4;

	/**
	 * Sort the event list according to the schedule start time of broadcast event.
	 */
	public static final int EVENT_START_TIME_DOWNLOADED_BY_END_TIME = 5;

	/**
	 * This sort will put the downloaded assets first in the list, then the failed assets.
	 * When comparing two downloaded assets or two failed assets, the booking time will be the considered.
	 */
	public static final int EVENT_DOWNLOADED_FIRST = 6;

	/**
	 * Sort the event list according to the event expiration time.
	 */
	public static final int EVENT_EXPIRATION_TIME = 7;
}
//[FEATURE_IXTV_END]//
