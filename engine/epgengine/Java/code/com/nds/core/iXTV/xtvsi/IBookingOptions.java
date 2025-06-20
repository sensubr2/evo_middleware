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
 *  File Name           :  IBookingOptions.java	             			*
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

import com.nds.core.iXTV.xtvsi.internal.IBookingOptionsImpl;

/**
 * <p>
 * <code>IBookingOptions</code> provides an interface for the service event
 * booking options(i.e properties).
 * </p>
 * 
 * <p>
 * It provides methods for the application to get/set the event booking
 * properties.
 * </p>
 */

public abstract class IBookingOptions {

	/**
	 * Method returns the instance of Event IBookingOptions with default values.
	 * 
	 * @return IBookingOptions Object
	 */
	public static IBookingOptions getBookingOptions() {
		return new IBookingOptionsImpl();
	}

	/**
	 * Retrieves the booking type
	 * 
	 * @return booking type.
	 *            Supported booking types are:
	 *            {@value IBookingType.SCHEDULER_RECORD}
	 *            {@value IBookingType.SERIES_RECORD}
	 */
	public abstract int getBookingType();

	/**
	 * Sets the booking type.
	 * 
	 * @param bookingType
	 *            Supported booking types are:
	 *            {@value IBookingType.SCHEDULER_RECORD}
	 *            {@value IBookingType.SERIES_RECORD}
	 *            
	 * @throws IllegalArgumentException For invalid booking types.
	 * 			  	 
	 **/
	public abstract void setBookingType(int bookingType);
}
//[FEATURE_IXTV_END]//
