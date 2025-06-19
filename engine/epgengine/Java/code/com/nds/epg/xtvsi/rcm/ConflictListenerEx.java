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
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.xtvsi.rcm								*
 *  File Name           :  ConflictListenerEx.java 	 				            *
 *  Author              :  Ashwin N
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.xtvsi.rcm;

/**
 * <p>
 * <code>ConflictListenerEx</code> is an interface which notifies all the
 * immediate and resolved Conflicts. ConflictListener is extended to
 * ConflictListenerEx to get notifications for conflict resolved as well
 *
 * </p>
 */
public interface ConflictListenerEx {

	/**
	 * Conflict opened notification type
	 */
	public static final int CONFLICT_NOTIFICATION_TYPE_OPENED = 352;

	/**
	 * Conflict resolved notification type
	 */
	public static final int CONFLICT_NOTIFICATION_TYPE_RESOLVED = 353;

	/**
	 * Posts the Immediate and resolved conflict notifications. Immediate
	 * conflict notification is posted for conflict types DISK_IMMEDIATE and
	 * TUNER_IMMEDIATE. Conflict resolved notification is posted for
	 * DISK_IMMEDIATE and TUNER_IMMEDIATE and TUNER_PREDICTED conflict types.
	 *
	 * @param conflictInfo
	 *            will give the values of com.nds.epg.xtvsi.rcm.ConflictInfo.
	 *            Conflict reason is applicable only for the notification type
	 *            CONFLICT_NOTIFICATION_TYPE_OPENED and conflict type
	 *            TUNER_IMMEDIATE.
	 *
	 */
	public void conflictNotificationEx(ConflictInfo conflictInfo);

}
