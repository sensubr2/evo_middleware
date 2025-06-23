/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.device.swupdate
 *  File Name           :  SoftwareUpdateStatus.java
 *  Author              :  
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This interface provides software update status and progress information to
 * the application
 * 
 */
public interface SoftwareUpdateStatus {

	/**
	 * This constant represents the software update process has not completed
	 * yet
	 */
	public static final int STATUS_INVALID = -1;

	/**
	 * The constant to represent the software update process has completed
	 * successfully
	 */
	public static final int STATUS_SUCCESS = 0;

	/**
	 * The constant to represent the software update has failed
	 */
	public static final int STATUS_FAILED = 1;

	/**
	 * The constant to represent the software update has been cancelled
	 */
	public static final int STATUS_CANCELLED = 2;

	/**
	 * This method is used to get the software update progress in percentage.
	 *
	 * @return The software update progress in percentage
	 *
	 */
	public int getProgressPercentage();

	/**
	 * This method provides the current state information.
	 * 
	 * @return Current state of the software update.
	 * 
	 *         The application can would get anyone of the following values:
	 *         <ol>
	 *         <li>{@link SoftwareUpdateStates#SW_STATE_NONE},</li>
	 *         <li>{@link SoftwareUpdateStates#SW_STATE_CONFIGURED},</li>
	 *         <li>{@link SoftwareUpdateStates#SW_STATE_STARTED},</li>
	 *         <li>{@link SoftwareUpdateStates#SW_STATE_IN_PROGRESS},</li>
	 *         <li>{@link SoftwareUpdateStates#SW_STATE_COMPLETED}</li>
	 *         </ol>
	 */
	public int getState();

	/**
	 * This method provides the status if the software update has completed.
	 * 
	 * @return Status The status would be anyone of the following
	 *         {@link SoftwareUpdateStatus#STATUS_INVALID} if the current
	 *         state is not {@link SoftwareUpdateStates#SW_STATE_COMPLETED}
	 *         <ol>
	 *         <li>{@link SoftwareUpdateStatus#STATUS_SUCCESS}</li>
	 *         <li>{@link SoftwareUpdateStatus#STATUS_FAILED}</li>
	 *         <li>{@link SoftwareUpdateStatus#STATUS_CANCELLED}</li>
	 *         </ol>
	 */
	public int getCompletedStatus();

	/**
	 * This method provides more information about the software update failure
	 * scenarios
	 * 
	 * @return {@link SoftwareUpdateErrorInfo} This object contains more
	 *         information about what caused the software update failure
	 */
	public SoftwareUpdateErrorInfo getSoftwareUpdateErrorInfo();

}
