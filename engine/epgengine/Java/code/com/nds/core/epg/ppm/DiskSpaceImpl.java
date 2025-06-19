/* ******************************************************************************
 *           Copyright (c) 2015       : CISCO 					             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in CISCO       						*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  ppm													*
 *  Task/Module Name    :  com.nds.core.epg.ppm									*
 *  File Name           :  DiskSpaceImpl.java                 					*
 *  Author              :  Chinnu                                        		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get disk space information    			*
 *                      :                                                      	*
 ********************************************************************************
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.ppm;

import com.nds.epg.system.DiskException;
import com.nds.epg.system.DiskSpace;

/* DiskSpaceImpl implements interface'DiskSpace' from 'system' package.
 *
 * For getting disk quota information from 'cloud', PPM framework used to get in asynchronous manner.
 * So interface 'DiskSpace' used as it is from 'system' package and implemented in PPM package.   
 * Currently for the target 'nPVR' is only supported with disk quota information in terms of Duration.
 */

public class DiskSpaceImpl implements DiskSpace {
	private int fullDuration;
	private int freeDuration;
	private int usedDuration;
	private int estimatedDuration;

	protected DiskSpaceImpl(int fullDuration, int freeDuration,
			int estimatedDuration, int usedDuration) {
		this.fullDuration = fullDuration;
		this.freeDuration = freeDuration;
		this.estimatedDuration = estimatedDuration;
		this.usedDuration = usedDuration;
	}

	/*
	 * (non-Javadoc) Not implemented, which will be realized for 'local' target.
	 * As of now 'cloud' gives disk information in terms of Duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getFullSize()
	 */
	public int getFullSize() {
		return 0;
	}

	/*
	 * (non-Javadoc) Not implemented, which will be realized for 'local' target.
	 * As of now 'cloud' gives disk information in terms of Duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getUsedSize()
	 */
	public int getUsedSize() {
		return 0;
	}

	/*
	 * (non-Javadoc) Not implemented, which will be realized for 'local' target.
	 * As of now 'cloud' gives disk information in terms of Duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getFreeSize()
	 */
	public int getFreeSize() {
		return 0;
	}

	/*
	 * (non-Javadoc) Not implemented, which will be realized for 'local' target.
	 * As of now 'cloud' gives disk information in terms of Duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getEstimatedSize()
	 */
	public int getEstimatedSize() {
		return 0;
	}

	/*
	 * (non-Javadoc)Not implemented, which will be realized for 'local' target.
	 * As of now 'cloud' gives disk information in terms of Duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getActualFreeSize()
	 */
	public int getActualFreeSize() throws DiskException {
		return 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * returns Total duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getFullDuration()
	 */
	public int getFullDuration() {
		return this.fullDuration;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * returns Recorded duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getUsedDuration()
	 */
	public int getUsedDuration() {
		return this.usedDuration;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * returns Free duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getFreeDuration()
	 */
	public int getFreeDuration() {
		return this.freeDuration;
	}

	/*
	 * (non-Javadoc) returns booked content duration
	 * 
	 * @see com.nds.epg.system.DiskSpace#getEstimatedDuration()
	 */
	public int getEstimatedDuration() {
		return this.estimatedDuration;
	}

    /*
     * (non-Javadoc) Not implemented
     * 
     * @see com.nds.epg.system.DiskSpace#getDownloadedDiskSize()
     */
    public int getDownloadedDiskSize() throws DiskException {
        return 0;
    }

}
