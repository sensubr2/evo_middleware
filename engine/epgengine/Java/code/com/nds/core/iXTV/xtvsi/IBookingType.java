//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *          Copyright (c) 2014       : CISCO -  SPGTV		           	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi;			        			*
 *  File Name           :  iBookingType.java                	    			*
 *  Author              :                                                   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various booking types	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:30  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

/**
 * Interface provides the Booking types.
 */
public interface IBookingType {
	/**
	 * This field will indicate that the event is not booked. If this type has
	 * been used during booking there will be no effect.
	 */
	public static final int NONE = 65534;

	/**
	 * To Book the event for scheduled recording.
	 *
	 *Note:IBookingType.SCHEDULER_RECORD nothing but a REMOTE BOOKING in case of Interactive record
	 */
	public static final int SCHEDULER_RECORD = 10;

	/**
	 * To Book the series event for recording
	 */
	public static final int SERIES_RECORD = 6;

	/**
	 * To check whether the booking type of the IXTVEvent was XPUSH.
	 */
	public static final int XPUSH = 7;
}
//[FEATURE_IXTV_END]//
