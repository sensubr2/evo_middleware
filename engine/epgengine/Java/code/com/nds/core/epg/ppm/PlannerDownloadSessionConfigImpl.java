/* **************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  PPM
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerDownloadSessionConfigImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :  Implementation of download session configuration interface
 *  
 ******************************************************************************/
package com.nds.core.epg.ppm;

import com.nds.epg.ppm.PlannerDownloadSessionConfig;
import com.nds.epg.ppm.PlannerParam;

/*
 * <PlannerDownloadSessionConfigImpl> implement PlannerDownloadSessionConfig
 * 
 */
public class PlannerDownloadSessionConfigImpl extends
		PlannerDownloadSessionConfig {

	private int sessionStartType;
	private int sessionQueueOption;
	private int sessionConfigInfo;
	private int startTime;
	private int sessionType;

	/* Default constructor */
	private PlannerDownloadSessionConfigImpl() {
		// default constructor
	}

	/* Constructor invoked from PlannerSessionConfig */
	public PlannerDownloadSessionConfigImpl(final int type) {
		sessionType = type;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerDownloadSessionConfig#getSessionStartType()
	 */
	public int getSessionStartType() {
		return this.sessionStartType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.ppm.PlannerDownloadSessionConfig#setSessionStartType(int)
	 */
	public void setSessionStartType(final int startType) {
		if (startType < PlannerParam.SessionParam.SessionStartType.IMMEDIATE
				|| startType > PlannerParam.SessionParam.SessionStartType.MANUAL) {
			throw new IllegalArgumentException();
		}
		this.sessionStartType = startType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerDownloadSessionConfig#getSessionQueueOption()
	 */
	public int getSessionQueueOption() {
		return this.sessionQueueOption;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.ppm.PlannerDownloadSessionConfig#setSessionQueueOption(int)
	 */
	public void setSessionQueueOption(final int queueOption) {
		if (queueOption < PlannerParam.SessionParam.SessionQueueOption.ADD_TO_BOTTOM
				|| queueOption > PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP) {
			throw new IllegalArgumentException();
		}
		this.sessionQueueOption = queueOption;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerDownloadSessionConfig#getSessionConfigInfo()
	 */
	public int getSessionConfigInfo() {
		return this.sessionConfigInfo;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.ppm.PlannerDownloadSessionConfig#setSessionConfigInfo(int)
	 */
	public void setSessionConfigInfo(final int sessionConfigInfo) {
		if (sessionConfigInfo < PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG
				|| sessionConfigInfo > PlannerParam.SessionParam.SessionConfigInfo.IGNORE_PREV_TRANSFER_ON_START_FLAG) {
			throw new IllegalArgumentException();
		}
		this.sessionConfigInfo = sessionConfigInfo;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerDownloadSessionConfig#setStartTime(int)
	 */
	public void setStartTime(final int startTime) {
		if (startTime <= 0) {
			throw new IllegalArgumentException();
		}
		this.startTime = startTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerDownloadSessionConfig#getStartTime()
	 */
	public int getStartTime() {
		return this.startTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerSessionConfig#geSessionType()
	 */
	public int geSessionType() {
		return this.sessionType;
	}
}
