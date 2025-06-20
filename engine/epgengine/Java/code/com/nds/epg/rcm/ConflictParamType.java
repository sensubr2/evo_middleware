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
 *  File Name           :  ConflictParamType.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all kind conflict param type.
 *
 ******************************************************************************/
package com.nds.epg.rcm;

import com.nds.epg.system.DiskPartitionType;

/**
 * <code>ConflictParamType</code> provides different conflict parameter types to
 * application for creating the conflict controller and performing the conflict
 * management.
 * 
 * @see ResourceConflictManager#createConflictController(java.util.Hashtable)
 */

public interface ConflictParamType {

	/**
	 * Constant to indicate the locator to be used in conflict controller.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Locator} object as the corresponding value for it and locator
	 * object must be having valid event or service reference based on type of
	 * conflict management . <br>
	 * This locator will be used as a conflict initiator.
	 * </p>
	 */
	public static final int LOCATOR = 1;

	/**
	 * Constant to indicate the target type for the conflict management.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having any one value from {@link PlannerParam.TargetType}
	 * .
	 * </p>
	 * 
	 */
	public static final int TARGET_TYPE = 2;

	/**
	 * Constant to indicate the target name for the conflict management.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link String} object as the corresponding value for it and String object
	 * must be having target string as UDN .It can be used for set the MDN
	 * (server location) for home network booking.
	 * </p>
	 * 
	 * 
	 */
	public static final int TARGET_NAME = 3;

	/**
	 * Constant to indicate the conflict initiator item type .
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having valid item type i.e. one among
	 * {@link ConflictParam.ConflictItemType}.
	 * </p>
	 */
	public static final int CONFLICT_ITEM_TYPE = 4;

	/**
	 * Constant to indicate the disk partition type to be consider for initiator
	 * item type .
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having partition type i.e. one among
	 * {@link DiskPartitionType}.
	 */
	public static final int DISK_PARTITION_TYPE = 5;

	/**
	 * Constant to indicate the start time of TBR.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Long} object as the corresponding value for it and Long object
	 * must be having a valid start time.
	 */
    public static final int TBR_START_TIME = 6;

	/**
	 * Constant to indicate the duration of TBR.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Long} object as the corresponding value for it and Long object
	 * must be having a valid duration.
	 */
    public static final int TBR_DURATION = 7;
}