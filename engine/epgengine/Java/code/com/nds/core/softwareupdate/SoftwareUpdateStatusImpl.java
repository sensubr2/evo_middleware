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
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  SoftwareUpdateStatusImpl.java
 *  Author              :  
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * <code>SoftwareUpdateStatusInfoImpl</code> provides an interface to the
 * application to get the software upgrade status and progress information
 */
public class SoftwareUpdateStatusImpl implements SoftwareUpdateStatus {

	private SoftwareUpdateErrorInfo softwareUpdateErrorInfo;
	private int progressPercentage;
	private int status;
	private int state;

	protected SoftwareUpdateStatusImpl() {
			this.softwareUpdateErrorInfo = new SoftwareUpdateErrorInfoImpl();
			progressPercentage = 0;
			status = 0;
			state = 0;
	}

	/**
	 * Method to get the software upgrade progress in percentage
	 *
	 * @return The software upgrade progress in percentage
	 *
	 */
	public int getProgressPercentage() {
		return this.progressPercentage;
	}

	/**
	 * This method provides the status if the software update has completed.
	 *
	 * @return Status The status would be anyone of the following
	 *         <ol>
	 *         <li>{@link SoftwareUpdateStatus#STATUS_INVALID} if the
	 *         current state is not {@link SoftwareUpdateStates#SW_STATE_COMPLETED}
	 *         </li>
	 *         <li>{@link SoftwareUpdateStatus#STATUS_SUCCESS}</li>
	 *         <li>{@link SoftwareUpdateStatus#STATUS_FAILED}</li>
	 *         <li>{@link SoftwareUpdateStatus#STATUS_CANCELLED}</li>
	 *         </ol>
	 */
	public int getCompletedStatus() {
		return this.status;
	}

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
	public int getState() {
		return this.state;
	}

	/**
	 * This method provides more information about the software update failure
	 * scenarios
	 *
	 * @return {@link SoftwareUpdateErrorInfo} This object contains more
	 *         information about what caused the software update failure
	 */
	public SoftwareUpdateErrorInfo getSoftwareUpdateErrorInfo() {
		return this.softwareUpdateErrorInfo;
	}

}
