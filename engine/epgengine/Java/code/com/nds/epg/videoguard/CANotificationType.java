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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  CANotificationType.java 								*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:35:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

/**
 * An interface to determine whether the event for which CA Notification is
 * sent, is being currently viewed or is an event scheduled in the future.
 * 
 * @see com.nds.epg.videoguard.CAStatusListener#caStatusChange(CAStatus, int,
 *      com.nds.epg.si.event.EventLocator, int)
 */
public interface CANotificationType {
	/**
	 * Notification is for future event.
	 */
	public static final int FUTURE_EVENT = 0;

	/**
	 * Notification is for current event.
	 */
	public static final int CURRENT_EVENT = 1;
}