//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi.internal									*
 *  File Name           :  IBookingOptionsImpl.java                          	*
 *  Author              :   Sunil H                                     				*	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                              *                                                                              	*
 ****************************************************************************** */
package com.nds.core.iXTV.xtvsi.internal;

import com.nds.core.iXTV.xtvsi.IBookingOptions;
import com.nds.core.iXTV.xtvsi.IBookingType;

/**
 * <p>
 * <code>IBookingOptionsImpl</code> is an implementation class.
 * </p>
 *
 * <p>
 * <code>IBookingOptionsImpl</code>Implements the <code>IBookingOptions</code>interface .
 * </p>
 */
public class IBookingOptionsImpl extends IBookingOptions {

	private int bookingType = IBookingType.SCHEDULER_RECORD;

	public int getBookingType() {
		return bookingType;
	}

	public void setBookingType(final int bookingType) {
		this.bookingType = bookingType;
	}

}
//[FEATURE_IXTV_END]//