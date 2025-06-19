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
 *  File Name           :  XTVDiskControlImpl.java                 				*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv disk utilites    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Jul 27 2006 14:25:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.DiskControl;
import com.nds.epg.system.DiskException;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.system.DiskSpace;

public class DiskControlImpl implements DiskControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_DISK_DEL_MODE_MASK = 0x0001;

	private static final int COMMIT_DISK_EVENT_CONFLICT_NOTIFY_TIME_MASK = 0x0002;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * Disk Deletion Mode
	 */
	private int diskDelMode;

	/**
	 * Disk Event Conflict Notification time
	 */
	private int diskEventConflictNotifyTime;

	public DiskControlImpl() {
		commitMask = COMMIT_NONE_MASK;
		diskDelMode = 0;
		diskEventConflictNotifyTime = 0;
	}

	/**
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public int getDiskEventDeletionMode() {
		return diskDelMode;
	}

	/**
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public int getDiskEventConflictNotificationTime() {
		return diskEventConflictNotifyTime;
	}

	/**
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public int getDiskSize(final int partionId, final int type)
			throws InvalidParameterException, DiskException {

		if (partionId < DiskPartitionType.USER
				|| partionId > DiskPartitionType.MASTER) {
			throw new InvalidParameterException(0, "QuotaId must between (0-2)");
		}
		final int size = natGetDiskSize(partionId, type);

		if (size == JNI.ERROR) {
			throw new DiskException(DiskException.GET_FAILED);
		}
		return size;
	}

	/**
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public int getDiskDurationTime(final int partionId,final  int type)
			throws InvalidParameterException, DiskException {

		if (partionId < DiskPartitionType.USER
				|| partionId > DiskPartitionType.MASTER
				|| (partionId != DiskPartitionType.USER && type == 3)) {
			throw new InvalidParameterException(0,
					"Not valid partionId for the given type");
		}
		final int time = natGetDiskDurationTime(partionId, type);

		if (time == JNI.ERROR) {
			throw new DiskException(DiskException.GET_FAILED);
		}
		return time;
	}

	/*
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public DiskSpace getDiskSpace(final int partionType)
			throws IllegalArgumentException, DiskException {
		if (partionType < DiskPartitionType.USER
				|| partionType > DiskPartitionType.MASTER) {
			throw new IllegalArgumentException("partionType must between (0-2)");
		}
		return ((DiskSpace) new DiskSpaceImpl(partionType));
	}

	/**
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public void setDiskEventDeletionMode(final int mode)
			throws InvalidParameterException {

		if (mode < DISK_EVENT_DELETION_MODE_AUTOMATIC
				|| mode > DISK_EVENT_DELETION_MODE_MANUAL) {
			throw new InvalidParameterException(0,
					"Deletion_mode must between (0-2)");
		}

		diskDelMode = mode;
		commitMask |= COMMIT_DISK_DEL_MODE_MASK;
	}

	/**
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public void setDiskEventConflictNotificationTime(final int conflictNotifyTime)
			throws InvalidParameterException {

		if (conflictNotifyTime < 0) {
			throw new InvalidParameterException(0,
					"diskDurationTime must between Positive");
		}

		diskEventConflictNotifyTime = conflictNotifyTime;
		commitMask |= COMMIT_DISK_EVENT_CONFLICT_NOTIFY_TIME_MASK;
	}

	/**
	 * See com.nds.epg.system.XTVDiskControl for more information
	 */
	public void formatDisk(final int partionId) throws InvalidParameterException,
			DiskException {

		if (partionId < DiskPartitionType.USER
				|| partionId > DiskPartitionType.MASTER) {
			throw new InvalidParameterException(0, "QuotaId must between (0-2)");
		}
		final int ret = natFormatDisk(partionId);

		if (ret == JNI.ERROR) {
			throw new DiskException(DiskException.DISK_OPERATION_FAILED);
		}
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return commitMask;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setXTVDiskControl method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	/* Native method to get the Disk Event deletion mode */

	private static native int natGetDiskSize(int partionId, int type);

	private static native int natGetDiskDurationTime(int partionId, int type);

	private static native int natFormatDisk(int partion);
}
