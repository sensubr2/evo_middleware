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
 *  Project Name        :  PPM
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerSessionControlData.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for Session control operation data.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

import com.nds.core.epg.ppm.PlannerSessionControlDataImpl;

/**
 * <code>PlannerSessionControlData</code> provides the application with an
 * interface to set different session control operations, provides with the
 * API's to set the session control operations, which should be an input value
 * to hash {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])}
 * with {@link PlannerRequestParamType#SESSION_CONTROL_DATA} when planner
 * request info is being formed using {@link PlannerRequestType#SESSION_CONTROL} <br>
 * <Note>: Its provides the value pair in Hash table where key is
 * {@link PlannerRequestParamType#SESSION_CONTROL_DATA}.
 * 
 * @see PlannerRequest
 * @see PlannerRequestInfo#setRequestParams(java.util.Hashtable[])
 * @see PlannerRequestParamType
 */
public abstract class PlannerSessionControlData {
	
	/**
	 * Method to get the session configuration object based on session type.
	 */
	public static PlannerSessionControlDataImpl getPlannerSessionControlData() {
		return new PlannerSessionControlDataImpl();
	}

	/**
	 * Set the session operation type.
	 * 
	 * @param operationType
	 *            The operation type to be set
	 * @see PlannerParam.SessionParam.SessionOperationType
	 * @throws IllegalArgumentException
	 *             If operation type is other than
	 *             {@link PlannerParam.SessionParam.SessionOperationType}
	 */
	public abstract void setOperationType(int operationType);

	/**
	 * Get the session operation type.
	 * 
	 * @return Operation type
	 * 
	 * @see PlannerParam.SessionParam.SessionOperationType
	 */
	public abstract int getOperationType();

	/**
	 * Set the session re-start option.
	 * 
	 * @param startOption
	 *            The start option to be set
	 * @throws IllegalArgumentException
	 *             If start option is other than
	 *             {@link PlannerParam.SessionParam.SessionStartOption}
	 * @see PlannerParam.SessionParam.SessionStartOption
	 */
	public abstract void setStartOption(int startOption);

	/**
	 * Get the start option.
	 * 
	 * @return startOption
	 * 
	 * @see PlannerParam.SessionParam.SessionStartOption
	 */
	public abstract int getStartOption();

	/**
	 * Set the session pause option.
	 * 
	 * @param suspendReason
	 *            The Pause reason to be set
	 * @throws IllegalArgumentException
	 *             If pause reason is other than
	 *             {@link PlannerParam.SessionParam.SessionSuspendReason}
	 * @see PlannerParam.SessionParam.SessionSuspendReason
	 */
	public abstract void setSuspendReason(int suspendReason);

	/**
	 * Get the session suspend reason
	 * 
	 * @return suspend / pause reason
	 * 
	 * @see PlannerParam.SessionParam.SessionSuspendReason
	 */
	public abstract int getSuspendReason();

	/**
	 * Set the session stop option.
	 * 
	 * @param stopOption
	 *            The stop option to be set
	 * @throws IllegalArgumentException
	 *             If stopOption is other than
	 *             {@link PlannerParam.SessionParam.SessionStopOption}
	 * @see PlannerParam.SessionParam.SessionStopOption
	 */
	public abstract void setStopOption(int stopOption);

	/**
	 * Get the session stop option.
	 * 
	 * @return stop option
	 * 
	 * @see PlannerParam.SessionParam.SessionStopOption
	 */
	public abstract int getStopOption();

}