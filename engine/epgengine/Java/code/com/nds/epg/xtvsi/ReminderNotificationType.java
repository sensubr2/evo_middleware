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
 *  File Name           :  ReminderNotificationType.java    					*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   satisha  $$Date:   Oct 18 2006 17:09:52  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface values describe the notification type of the reminder listner.
 * 
 */
public interface ReminderNotificationType {
	
	/**
	 * To notify for the reminder
	 */
	public static final int REMINDER = 1;

	/**
	 * To notify for Auto tune of the event.
	 */
	public static final int TUNE = 2;

}
