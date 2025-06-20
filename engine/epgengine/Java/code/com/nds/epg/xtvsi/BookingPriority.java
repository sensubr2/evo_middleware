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
 *  File Name           :  BookingPriority.java                 				*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:54  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface provides the values of Booking priority of the Event.
 * 
 */
public interface BookingPriority {

	/**
	 * The booking priority of scheduled event recording/remind.
	 */
	public static final int EXPLICIT_EVENT = 5;

	/**
	 * The allowed range of booking priority for the collection events.
	 */
	public static final int COLLECTION_EVENT_MAX = 7;

	public static final int COLLECTION_EVENT_MIN = 5;

	/**
	 * The allowed range of booking priority for the headend push events.
	 */
	public static final int PUSH_EVENT_MAX = 0x7fffffff;

	public static final int PUSH_EVENT_MIN = 0x70000000;

	/**
	 * The booking priority of scheduled event as s/w download
	 */
	public static final int MANDATORY_SOFTWARE_DOWNLOAD = 7;

}
