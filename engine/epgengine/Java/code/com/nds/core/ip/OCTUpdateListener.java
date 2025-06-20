/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG Engine                                           * 	    *
 *  Task/Module Name    :  Proj.com.nds.core.ip								    *
 *  File Name           :  OCTUpdateListner.java  								*
 *  Author              :  SHIV KEDIA                                      	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

/**
 * <br>
 * The OCTUpdateListener object implements the interface that is to be used by
 * application to receive an OCT event notification at startup, from IP manager.
 * this is also notified when IP manager receive a notification for update of
 * OCT. <br>
 * This listener will notify the arrival of OCT Event to application. <br>
 * As soon as application will receive an new OCT event they can update there IP
 * diagnostics and ip provision information[i.e ServerInfo]. <br>
 * This event will notified by IP manager to the application when the OCT is
 * acquired for the first time or whenever a new version OCT acquired.

 
 * This notification method needs to be implemented by the application if it
 * has to receive the notification of OCT event from Engine. <br>
 */
public interface OCTUpdateListener {
	/**
	 * This will give the OCT event i.e. NEW_OCT_ACQUIRED event status
	 * 
	 */
	public static final int NEW_OCT_ACQUIRED = 0;

	/**
	 * As soon as application will receive an new OCT event they should update
	 * their IP diagnostics and provision information.
	 * 
	 * @param notificationType -
	 *            integer denoting the type of OCT event notification.
	 */
	public void notifyStatus(int notificationType);
}

