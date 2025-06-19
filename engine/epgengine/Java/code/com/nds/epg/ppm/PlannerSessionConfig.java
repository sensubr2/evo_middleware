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
 *  File Name           :  PlayerSessionConfig.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface for session configuration
 *  
 ******************************************************************************/
package com.nds.epg.ppm;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.ppm.PlannerDownloadSessionConfigImpl;

/**
 * <code>PlannerSessionConfig</code> interface provides with the API's to set
 * the session configuration which should be an input value to hash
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
public abstract class PlannerSessionConfig {

	/**
	 * Method to get the session configuration object based on session type.
	 * 
	 * @param sessionType
	 *            : Shall be one of
	 *            {@link PlannerParam.SessionParam.SessionType#DOWNLOAD},
	 *            {@link PlannerParam.SessionParam.SessionType#TRANSCODE}
	 * @return sessionConfig object. {@link PlannerDownloadSessionConfig} for
	 *         {@link PlannerParam.SessionParam.SessionType#DOWNLOAD}.
	 * @throws FeatureNotSupportedException
	 *             : if give session type is not supported in system.
	 */
	public static PlannerSessionConfig getPlannerSessionConfig(final int sessionType) {
		int feature_id = 0;
		//[FEATURE_IP_PDL_START]//
		if (sessionType == PlannerParam.SessionParam.SessionType.DOWNLOAD) {
			return new PlannerDownloadSessionConfigImpl(sessionType);
		} else
		//[FEATURE_IP_PDL_END]//
		{
			/* map session type to FeatureNotSupportedException id */
			switch (sessionType) {
			case PlannerParam.SessionParam.SessionType.DOWNLOAD:
				feature_id = FeatureNotSupportedException.FEATURE_IP_PDL;
				break;
			default:
				feature_id = FeatureNotSupportedException.FEATURE_UNKNOWN;
				break;
			}
			throw new FeatureNotSupportedException(feature_id);
		}
	}

	/**
	 * Method to get the session type
	 * 
	 * @return {@link PlannerParam.SessionParam.SessionType}
	 */
	public abstract int geSessionType();

}
