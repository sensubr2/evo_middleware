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
 *  Task/Module Name    :  com.nds.epg.si										*
 *  File Name           :  XTVEventReminderListener.java           				*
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
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Oct 18 2006 17:08:04  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi;

import com.nds.epg.si.event.EventLocator;

/**
 * Listener interface for the xtv event reminder notification.
 */
public interface ReminderListener {

	/**
	 * Method will be triggered by the XTV Event reminder sub system.
	 * 
	 * @param eventLocator
	 *            the xtv event locator of the event booked for REMIND/AUTOTUNE
	 *            REMIND.
	 * @param notificationType
	 *            gives the values of com.nds.epg.xtvsi.ReminderNotificationType
	 */
	public void reminderNotification(EventLocator eventLocator,
			int notificationType);
}
