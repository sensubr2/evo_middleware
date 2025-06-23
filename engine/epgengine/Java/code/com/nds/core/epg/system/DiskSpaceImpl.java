/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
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
 *  File Name           :  DiskSpaceImpl.java                 				*
 *  Author              :  Bharathi S                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get disk space information    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.DiskException;
import com.nds.epg.system.DiskSpace;

public class DiskSpaceImpl implements DiskSpace {

	private int partionType = 0;
	private int fullSize = 0;
	private int freeSize = 0;
	private int usedSize = 0;
	private int estimatedSize = 0;
	private int fullDuration = 0;
	private int freeDuration = 0;
	private int usedDuration = 0;
	private int estimatedDuration = 0;

	public DiskSpaceImpl(final int partionID) throws DiskException {
		this.partionType = partionID;
		this.fullSize = 0;
		this.freeSize = 0;
		this.usedSize = 0;
		this.estimatedSize = 0;
		this.fullDuration = 0;
		this.freeDuration = 0;
		this.usedDuration = 0;
		this.estimatedDuration = 0;
		if (natXTVControlGetDiskSpaceInfo(this) == JNI.ERROR) {
			throw new DiskException(DiskException.GET_FAILED);
		}
	}

	public int getFullSize() {
		return this.fullSize;
	}

	public int getFreeSize() {
		return this.freeSize;
	}

	public int getUsedSize() {
		return this.usedSize;
	}

	public int getEstimatedSize() {
		return this.estimatedSize;
	}

	public int getActualFreeSize() throws DiskException {
		final int actualFreeSize = natGetActualFreeDiskSize(this.partionType);
		if (actualFreeSize == JNI.ERROR) {
			throw new DiskException(DiskException.GET_FAILED);
		}
		return actualFreeSize;
	}

	public int getFullDuration() {
		return this.fullDuration;
	}

	public int getFreeDuration() {
		return this.freeDuration;
	}

	public int getUsedDuration() {
		return this.usedDuration;
	}

	public int getEstimatedDuration() {
		return this.estimatedDuration;
	}

    public int getDownloadedDiskSize() throws DiskException {
        final int downloadedDiskSize = natXTVControlGetDownloadedDiskSize();
        if (downloadedDiskSize == JNI.ERROR) {
            throw new DiskException(DiskException.GET_FAILED);
        }
        return downloadedDiskSize;
    }

	/* Native call */

	private static native int natXTVControlGetDiskSpaceInfo(
			DiskSpaceImpl thisObject);

	private static native int natGetActualFreeDiskSize(int partionID);

	private static native int natXTVControlGetDownloadedDiskSize();

}
