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
 *  Task/Module Name    :  com.nds.epg.xtvsi.rcm										*
 *  File Name           :  XTVResourceConflictListener.java 	 				*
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
 *  $Revision:   1.0.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:35:06  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi.rcm;

/**
 * <p>
 * <code>ConflictListener</code> is an interface which notifies all the
 * immediate Conflicts.
 *
 * </p>
 */
public interface ConflictListener {

	/**
	 * Posts the Immediate conflict notifications. This notification is posted
	 * for the conflict types DISK_IMMEDIATE & TUNER_IMMEDIATE only.
	 *
	 * @deprecated please use new method
	 *             {@link ConflictListenerEx#conflictNotificationEx(ConflictInfo)
	 *             ConflictListenerEx.conflictNotificationEx}
	 * @param xtvConflictType
	 *            will give the values of com.nds.epg.xtvsi.rcm.ConflictType
	 * @param conflictIdentifier
	 *            the identifier for the created conflict
	 * @param obj
	 *            Conflict reason is applicable only for the conflict type
	 *            TUNER_IMMEDIATE.
	 *            <p>
	 *            It will takes the values com.nds.epg.xtvsi.rcm.ConflictReason
	 *            </p>
	 * @return
	 *            <p>
	 *            TRUE - Conflict notification is handled by the application for
	 *            conflict resolution.
	 *            </p>
	 *            <p>
	 *            FALSE - Conflict notification is not handled by the
	 *            application. Conflict resolution is done by the Engine.
	 *            </p>
	 */
	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason);

}
