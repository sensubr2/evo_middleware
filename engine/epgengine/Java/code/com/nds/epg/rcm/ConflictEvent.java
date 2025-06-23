/* **************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all event conflict notification.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

import java.util.Hashtable;

/**
 * <code>ConflictEvent</code> is used to notify the system conflict event
 * notification to application.
 * <p>
 * This interface provides application to get the conflict information .
 * </p>
 * 
 * @see Releavnt methods and interfaces.<br>
 *      {@link ResourceConflictManager#addConflictListener(int, ConflictListener)}
 * <br>
 *      {@link ResourceConflictManager#removeConflictListener(int, ConflictListener)}
 * <br> {@link ConflictListener} <br> {@link ConflictParam.ConflictType}
 */
public interface ConflictEvent {

	/**
	 * Conflict notification type to indicate that there is conflict open for
	 * resolution.
	 */
	public static final int CONFLICT_NOTIFICATION_TYPE_CONFLICT_OPENED = 1;
	/**
	 * Conflict notification type to indicate that conflict is resolved.
	 */
	public static final int CONFLICT_NOTIFICATION_TYPE_CONFLICT_RESOLVED = 2;
	/**
	 * Conflict notification type to indicate that conflict is updated.
	 */
	public static final int CONFLICT_NOTIFICATION_TYPE_CONFLICT_UPDATED = 3;

	/**
	 * This can be used to get the conflict initiator which causes the run time
	 * conflict on system. To manage this run time conflict, Application has to
	 * create {@link ConflictController} by giving initiator to the method
	 * {@link ResourceConflictManager#createConflictController(Hashtable)}
	 * 
	 * @return data : A {@link Hashtable} object which has a key value pair
	 *         where each hash table item is a set of
	 *         <code><ConflictParamType, Object></code> where
	 *         {@link ConflictParamType} provides the constants for parameters
	 *         and {@link Object} provides the corresponding data.
	 *         <br>This method will return NULL if system is not able to generate the initiator.
	 * 
	 * @see {@link ConflictParamType} <br> {@link ConflictParam} <br>
	 *      {@link ResourceConflictManager#createConflictController(Hashtable)}
	 */

	public Hashtable getConflictInitiatorInfo();

	/**
	 * Method to get the type of conflicts which has happen in system.
	 * 
	 * @return conflictTypeMask : Mask of {@link ConflictParam.ConflictType} .
	 * 
	 *         <p>
	 *         <strong>Note:</strong> This mask can be used to query,test and
	 *         resolve the conflicts using different actions like <br>
	 *         {@link ConflictController#getConflictItemList(int)},<br>
	 *         {@link ConflictController#getConflictSets(int)},<br>
	 *         {@link ConflictController#testConflictResolution(int, ConflictItem[])}
	 *         {@link ConflictController#resolveConflict(int, ConflictItem[])} ,
	 *         <br>
	 *         {@link ConflictController#resolveConflict(int, ConflictSet)}
	 *         </p>
	 */

	public int getConflictTypeMask();

	/**
	 * Method to get the conflict notification type.<br>
	 * This indicate the current status of conflict.
	 * 
	 * @return currentConflictStatus : One of status from
	 *         {@link #CONFLICT_NOTIFICATION_TYPE_CONFLICT_OPENED}, <br>
	 *         {@link #CONFLICT_NOTIFICATION_TYPE_CONFLICT_RESOLVED}, <br>
	 *         {@link #CONFLICT_NOTIFICATION_TYPE_CONFLICT_UPDATED}
	 */

	public int getConflictNotificationType();
}
