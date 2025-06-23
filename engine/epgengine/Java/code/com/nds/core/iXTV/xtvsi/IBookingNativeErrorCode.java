//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO -  SPGTV			            	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :   com.nds.core.iXTV.xtvsi									*
 *  File Name           :  IBookingNativeErrorCode.java	             			*
 *  Author              :  Sunil H                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various IXtvSI module	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   satisha  $$Date:   May 20 2014 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

/**
 * Interface which maps the native Booking module related Error codes.
 */
public interface IBookingNativeErrorCode {

	/**
	 * Return code of native functions. native function returned with an error.
	 */
	public static final int ERROR = -1;

	/**
	 * Return code of native functions. native function returned with an Invalid parameter.
	 */
	public static final int PARAM_ERROR = -2;
	/**
	 * If the event already booked is trying to book again.
	 */
	public static final int ALREADY_BOOKED = -32;

	/**
	 * If the booking exceeds maximum allowed booking.
	 */
	public static final int EXCEEDS_MAXIMUM_BOOKING = -33;

	/**
	 * If the booking exceeds maximum allowed Collection booking.
	 */
	public static final int EXCEEDS_MAXIMUM_COLLECTION_BOOKING = -36;

	/**
	 * If the system time is not available.
	 */
	public static final int SYSTEM_TIME_NOT_AVAILABLE = -37;

	/**
	 * Bookmark limit exceeds for the recorded program.
	 */
	public static final int EXCEEDS_BOOKMARK_LIMIT = -38;

	/**
	 * If smart card is not authorized for recording.
	 */
	public static final int XTV_NOT_SUPPORTED = -39;

	/**
	 * If smart card is not inserted while booking current tuned event for
	 * record.
	 */
	public static final int CARD_NOT_INSERTED = -40;

	/**
	 * If smart card is not paired while booking current tuned event for record.
	 */
	public static final int CARD_NOT_PAIRED = -41;
}
//[FEATURE_IXTV_END]//