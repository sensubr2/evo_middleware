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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  ConflictInfoImpl.java        						*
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
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi.rcm;

import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * <p>
 * <code>ConflictInfoImpl</code> is the implementation of
 * <code>ConflictInfo</code>interface.
 * </p>
 *
 */
public class ConflictInfoImpl implements ConflictInfo {
	/**
	 * Identifier to a conflict.
	 */
	private int conflictIdentifier;

	/**
	 * Type of a Conflict.
	 */
	private int conflictType;

	/**
	 * Reason for the conflict.
	 */
	private int conflictReason;

	/**
	 * Notification type.
	 */
	private int notificationType;

	/**
	 * private default constructor
	 *
	 */
	public ConflictInfoImpl() {
		this.conflictIdentifier = ResourceConflictManager.INVALID_CONFLICT_IDENTIFER;
		this.conflictType = 0;
		this.conflictReason = 0;
		this.notificationType = ConflictListenerEx.CONFLICT_NOTIFICATION_TYPE_OPENED;
	}

	public ConflictInfoImpl(final int notificationType, final int conflictType, final int conflictIdentifier, final int conflictReason) {
		this.notificationType = notificationType;
		this.conflictType = conflictType;
		this.conflictIdentifier = conflictIdentifier;
		this.conflictReason = conflictReason;
	}

	public int getConfIdentifier() {
		return this.conflictIdentifier;
	}

	public int getConflictType() {
		return this.conflictType;
	}

	public int getConflictReason() {
		return this.conflictReason;
	}

	public int getNotificationType() {
		return this.notificationType;
	}

}
