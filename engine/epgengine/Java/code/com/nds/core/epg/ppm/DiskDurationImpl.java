/* ******************************************************************************
 *           Copyright (c) 2006       : Cisco Video Technologies            	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  DiskDurationImpl.java                 				*
 *  Author              :  Jatinder Pal                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get disk duration information    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.ppm;

import com.nds.epg.system.DiskDuration;

public class DiskDurationImpl implements DiskDuration {

	private long fullDuration;
	private long freeDuration;
	private long usedDuration;
	private long estimatedDuration;

	protected DiskDurationImpl(long fullDuration, long freeDuration,
			long estimatedDuration, long usedDuration) {
		super();
		this.fullDuration = fullDuration;
		this.freeDuration = freeDuration;
		this.usedDuration = usedDuration;
		this.estimatedDuration = estimatedDuration;
	}

	public long getFullDuration() {
		return fullDuration;
	}

	public long getUsedDuration() {
		return usedDuration;
	}

	public long getFreeDuration() {
		return freeDuration;
	}

	public long getEstimatedDuration() {
		return estimatedDuration;
	}

}
