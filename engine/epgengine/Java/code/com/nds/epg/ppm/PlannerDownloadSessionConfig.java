/* **************************************************************************
 *  Copyright (c) 2014  : NDS Ltd.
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
 *  File Name           :  PlayerDownloadSessionConfig.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface for PDL / Download session configuration
 *  
 ******************************************************************************/
package com.nds.epg.ppm;


/**
 * <code>PlannerDownloadSessionConfig</code> interface provides with the API's
 * to set the downlaod session configuration which should be an input value to hash
 * {@link PlannerRequestInfo#setRequestParams(java.util.Hashtable[])} with
 * {@link PlannerRequestParamType#SESSION_CONFIGURATION} when planner request
 * info is being formed using {@link PlannerRequestType#SESSION_CONTROL} <br>
 * <Note>It provides the value pair in Hash table where key is
 * {@link PlannerRequestParamType#SESSION_CONFIGURATION}.
 * 
 * @see PlannerRequest
 * @see PlannerRequestInfo#setRequestParams(java.util.Hashtable[])
 * @see PlannerRequestParamType
 */
public abstract class PlannerDownloadSessionConfig extends PlannerSessionConfig {

	/**
	 * Method to get the session start type
	 * 
	 * @return {@link PlannerParam.SessionParam.SessionStartType}
	 */
	public abstract int getSessionStartType();

	/**
	 * Method to set the download start type. Value set should be one defined in
	 * {@link PlannerParam.SessionParam.SessionStartType}
	 * 
	 * @param startType
	 *            The session start type
	 * @throws IllegalArgumentException
	 *             If start type set is other than
	 *             {@link PlannerParam.SessionParam.SessionStartType}
	 */
	public abstract void setSessionStartType(int startType);

	/**
	 * Method to get the Session queue option
	 * 
	 * @return {@link PlannerParam.SessionParam.SessionQueueOption}
	 */
	public abstract int getSessionQueueOption();

	/**
	 * Method to set the session queue option. Value set should be one defined
	 * in {@link PlannerParam.SessionParam.SessionQueueOption}
	 * 
	 * @param queueOption
	 *            The queue option
	 * @throws IllegalArgumentException
	 *             if queue option set is other than
	 *             {@link PlannerParam.SessionParam.SessionQueueOption}
	 */
	public abstract void setSessionQueueOption(int queueOption);

	/**
	 * Method to get the Session configuration info
	 * 
	 * @return {@link PlannerParam.SessionParam.SessionConfigInfo}
	 */
	public abstract int getSessionConfigInfo();

	/**
	 * Method to set the Session configuration info. Value set should be one
	 * defined in {@link PlannerParam.SessionParam.SessionConfigInfo}
	 * 
	 * @param sessionConfigInfo
	 *            The session configuration info
	 * @throws IllegalArgumentException
	 *             if session configuration info is set other than
	 *             {@link PlannerParam.SessionParam.SessionConfigInfo}
	 */
	public abstract void setSessionConfigInfo(int sessionConfigInfo);

	/**
	 * Method to set the start time of the session in case of scheduled start
	 * 
	 * @param startTime
	 *            Start time in mjd
	 * @throws IllegalArgumentException
	 *             If the start time is invalid
	 */
	public abstract void setStartTime(int startTime);

	/**
	 * Method to get the start time in mjd of the session in case of scheduled
	 * start
	 */
	public abstract int getStartTime();

}
