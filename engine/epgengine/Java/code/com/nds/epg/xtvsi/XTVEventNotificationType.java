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
 *  File Name           :  XTVEventListener.java                   				*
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
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 17:34:46  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi;

/**
 * <code>XTVEventNotificationType</code> provides an interface for the XTV
 * event notification type for which the notification has recieved.
 */
public interface XTVEventNotificationType {

	/**
	 * Notification if an event is booked
	 */
	public static final int BOOKED = 361;

	/**
	 * Notification if an event is canceled
	 */
	public static final int CANCELED = 360;

	/**
	 * Notification if an event updated
	 */
	public static final int UPDATED = 362;
	
	/**
	 * Notification if an event is booked on Home Network (MRDVR)
	 */
	public static final int BOOKED_ON_HOME_NETWORK = 10000;
	
	/**
	 * Notification if an event booking is failed on Home Network (MRDVR)
	 */
	public static final int BOOKING_FAILED_ON_HOME_NETWORK = 10001;
	
	/**
	 * Notification if an event is canceled on Home Network (MRDVR)
	 */
	public static final int CANCELED_ON_HOME_NETWORK = 10002;
	
	/**
	 * Notification if an event cancellation failed on Home Network (MRDVR)
	 */
	public static final int CANCELLATION_FAILED_ON_HOME_NETWORK = 10003;
}
