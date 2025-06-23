/* **************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  PPM
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  PlannerSessionControlDataImpl.java
 *  Author              :  Shrinivas Kamath
 *  Originated          :  Implementation for Planner session control data interface
 *  
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerSessionControlData;

/*
 *Implementation for PlannerSessionControlData
 * 
 */
public class PlannerSessionControlDataImpl extends PlannerSessionControlData {
	int operationType;
	int startOption;
	int suspendReason;
	int stopOption;

	/* Default constructor */
	public PlannerSessionControlDataImpl() {
		// default constructor
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#setOperationType(int)
	 */
	public void setOperationType(final int operationType) {
		if (operationType < PlannerParam.SessionParam.SessionOperationType.RESUME
				|| operationType > PlannerParam.SessionParam.SessionOperationType.DISABLE_ALL) {
			throw new IllegalArgumentException();
		}
		this.operationType = operationType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#getOperationType()
	 */
	public int getOperationType() {
		return operationType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#setStartOption(int)
	 */
	public void setStartOption(final int startOption) {
		if (startOption < PlannerParam.SessionParam.SessionStartOption.START_NOW
				|| startOption > PlannerParam.SessionParam.SessionStartOption.START_IN_TURN) {
			throw new IllegalArgumentException();
		}
		this.startOption = startOption;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#getStartOption()
	 */
	public int getStartOption() {
		return startOption;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#setSuspendReason(int)
	 */
	public void setSuspendReason(final int suspendReason) {
		if (suspendReason < PlannerParam.SessionParam.SessionSuspendReason.UNKNOWN
				|| suspendReason > PlannerParam.SessionParam.SessionSuspendReason.ABORTED_BY_USER) {
			throw new IllegalArgumentException();
		}
		this.suspendReason = suspendReason;

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#getPauseOption()
	 */
	public int getSuspendReason() {
		return suspendReason;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#setStopOption(int)
	 */
	public void setStopOption(final int stopOption) {
		if (stopOption < PlannerParam.SessionParam.SessionStopOption.NORMAL
				|| stopOption > PlannerParam.SessionParam.SessionStopOption.REMOVE_HISTORY) {
			throw new IllegalArgumentException();
		}
		this.stopOption = stopOption;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionControlData#getStopOption()
	 */
	public int getStopOption() {
		return stopOption;
	}
}
