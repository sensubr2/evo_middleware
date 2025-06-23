/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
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
 *  File Name           :  ConflictResolutionActionEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for conflict resolution and test operation notification.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

/**
 * <code>ConflictResolutionEvent</code> is used to notify the conflict
 * resolution or test operation result notification to application.
 * <p>
 * This interface have methods for application to get the conflict test or
 * resolution status.
 * </p>
 * 
 * @see <br>
 *      References : <br>
 *      ResourceConflictManager#createConflictController(java.util.Hashtable) <br>
 *      {@link ConflictController#testConflictResolution(int, ConflictItem[])} <br>
 *      {@link ConflictController#resolveConflict(int, ConflictItem[])} <br>
 *      {@link ConflictController#resolveConflict(int, ConflictSet)} <br>
 *      {@link ConflictActionListener} <br> {@link ConflictActionEvent}
 */

public interface ConflictResolutionActionEvent extends ConflictActionEvent {
	/**
	 * Conflict status is resolved.Conflict does exists.
	 */
	public static final int CONFLICT_RESOLUTION_STATUS_RESOLVED = 1;

	/**
	 * Conflict status is already resolved.Conflict does exists as its resolved
	 * by system.
	 */
	public static final int CONFLICT_RESOLUTION_STATUS_ALREADY_RESOLVED = 2;

	/**
	 * Conflict status is open or its not resolved. Conflict still exists.
	 */
	public static final int CONFLICT_RESOLUTION_STATUS_NOT_RESOLVED = 3;

	/**
	 * Conflict status to indicate that server is not responding during conflict
	 * resolution.
	 */
	public static final int CONFLICT_RESOLUTION_STATUS_NO_SERVER_RESPONSE = 4;

	/**
	 * Method to get the conflict test or resolution status.
	 * 
	 * @return conflictStaus : One of value from
	 *         {@link #CONFLICT_RESOLUTION_STATUS_RESOLVED},<br>
	 *         {@link #CONFLICT_RESOLUTION_STATUS_ALREADY_RESOLVED},<br>
	 *         {@link #CONFLICT_RESOLUTION_STATUS_NOT_RESOLVED},<br>
	 *         {@link #CONFLICT_RESOLUTION_STATUS_NO_SERVER_RESPONSE}
	 * 
	 */
	public int getConflictResolutionStatus();
}
