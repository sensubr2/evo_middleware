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
 *  File Name           :  ConflictStatus.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for conflict check event notification.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

/**
 * <code>ConflictStatus</code> is used to get the conflict status on each
 * target.
 * <p>
 * This interface have methods for application to get the conflict mask and
 * conflict target information.
 * </p>
 * 
 * @see <br>
 *      References : <br> {@link ConflictController#checkConflict()} <br>
 *      {@link ConflictActionListener#onConflictActionNotification(ConflictActionEvent)}
 * <br> {@link ConflictCheckActionEvent#getConflictStatus()} <br> {@link ConflictStatus} <br>
 *      {@link ConflictParam#ConflictType}
 */
public interface ConflictStatus {
	/**
	 * Constant to indicate the conflict check status on given target success.
	 */
	public static final int TARGET_STATUS_SUCCESS = 0;
	/**
	 * Constant to indicate the conflict check status on given target fails.
	 */
	public static final int TARGET_STATUS_FAILS = 1;

	/**
	 * Method to get the target information where conflict is present.
	 * 
	 * @return conflictTarget : {@link PlannerParam.TargetType} .
	 */
	public int getTargetType();

	/**
	 * Method to get the target identifier where conflict is present.
	 * 
	 * @return id : A string object which indicate the target identifier.
	 */
	public String getTargetIdentifier();

	/**
	 * Method to get the check conflict status which was performed on a target.
	 * If this returns {@link #TARGET_STATUS_SUCCESS} then only Application has
	 * to check {@link #getConflictMask()}.
	 * 
	 * @return status : Status of action will be either
	 *         {@link #TARGET_STATUS_SUCCESS} or {@link #TARGET_STATUS_FAILS}.
	 * 
	 */
	public int getTargetStatus();

	/**
	 * Method to get the conflict mask for given conflict target. This indicates
	 * the type of conflicts present on that target.
	 * 
	 * @return conflictMask : Which is mask of
	 *         {@link ConflictParam.ConflictType}.
	 */
	public int getConflictMask();

}
