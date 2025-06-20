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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  XTVDiskControl.java                   				*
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
 *  $Revision:   1.2  $$Author:   satisha  $$Date:   Apr 27 2007 17:59:52  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * <code>DiskControl</code> is the interface for managing of the Disk releated
 * utilites .
 * </p>
 * 
 */
public interface DiskControl {

	/**
	 * Automatic Disk Deletion Mode
	 */
	public static final byte DISK_EVENT_DELETION_MODE_AUTOMATIC = 0;

	/**
	 * Warns the user before the disk deletion is performed
	 */
	public static final byte DISK_EVENT_DELETION_MODE_WARNING = 1;

	/**
	 * Manual deletion mode of the disk
	 */
	public static final byte DISK_EVENT_DELETION_MODE_MANUAL = 2;

	/**
	 * Get the Disk Event deletion Mode
	 * 
	 * @return disk event deletion mode values of
	 *         i)DISK_EVENT_DELETION_MODE_AUTOMATIC
	 *         ii)DISK_EVENT_DELETION_MODE_MANUAL
	 *         iii)DISK_EVENT_DELETION_MODE_WARNING
	 */
	public int getDiskEventDeletionMode();

	/**
	 * Lower limit of the disk space at which Disk conflict notification should
	 * be recieved
	 * 
	 * @return Disk Conflict Notification time
	 */
	public int getDiskEventConflictNotificationTime();

	/**
	 * @deprecated Use the new API {@link #getDiskSpace(int)}<br>
	 *             Get the disk partion size in KB
	 * 
	 * @param partionType
	 *            takes values of com.nds.epg.xtv.settings.DiskPartionType
	 * @param mode
	 *            can take the following values
	 *            <p>
	 *            0- To get Full disk size
	 *            </p>
	 *            <p>
	 *            1- To get Used disk size
	 *            </p>
	 *            <p>
	 *            2- To get Free disk size
	 *            </p>
	 *            <p>
	 *            3 - To get Estimated disk size of the Booked programs. This
	 *            should be applied on the USER partition type only.
	 *            </p>
	 *            <p>
	 *            4 - To get Free disk size by adding the marked to delete
	 *            events size. This should be applied on the USER partition type
	 *            only.
	 *            </p>
	 * @return Disk Size according to Partition Type and Mode specified.
	 * @throws InvalidParameterException
	 *             If invalid parameter is used.
	 * @throws DiskException
	 *             If Disk is corrupted or get failed.
	 */
	public int getDiskSize(int partionType, int mode)
			throws InvalidParameterException, DiskException;

	/**
	 * @deprecated Use the new API {@link #getDiskSpace(int)}<br>
	 *             Get the disk partion size in Seconds
	 * 
	 * @param partionType
	 *            takes values of com.nds.epg.xtv.settings.DiskPartionType
	 * @param mode
	 *            can take the following values
	 *            <p>
	 *            0- To get Full disk duration
	 *            </p>
	 *            <p>
	 *            1- To get Used disk duration
	 *            </p>
	 *            <p>
	 *            2- To get Free disk duration
	 *            </p>
	 *            <p>
	 *            3 - To get Estimated disk duration of all Booked programs.
	 *            This should be applied on the USER partition type only.
	 *            </p>
	 * 
	 * @throws InvalidParameterException
	 *             If diskPartionType is not valid
	 * @throws DiskException
	 *             if Disk Operation Fails
	 * 
	 * @return Disk Duration Time in seconds according to the partition type
	 *         mentioned and mode specified
	 * 
	 */
	public int getDiskDurationTime(int partionType, int mode)
			throws InvalidParameterException, DiskException;

	/**
	 * This API will get the disk space object with current instance disk usage
	 * combinedly for all the disks that are connected to the box. If no external
	 * disks are connected then this API will return the disk space of only internal
	 * disk. The disk space values are retrived in size(KB) & duration(sec)
	 *
	 * @param partionType
	 *            {@link DiskPartitionType}
	 * @return DiskSpace object {@link DiskSpace}
	 * @throws IllegalArgumentException
	 *             If input parameter is Invaild
	 * @throws DiskException
	 *             if Disk Operation Fails throw
	 *             {@link DiskException#GET_FAILED}
	 */
	public DiskSpace getDiskSpace(int partionType)
			throws IllegalArgumentException, DiskException;

	/**
	 * Set the Disk event deletion Mode
	 * 
	 * @param eventDeletionMode
	 *            takes values of DiskControl.DISK_EVENT_DELETION_MODE_AUTOMATIC
	 *            ...
	 * @throws InvalidParameterException
	 *             If Deletion Mode is not between 0-2
	 */
	public void setDiskEventDeletionMode(int eventDeletionMode)
			throws InvalidParameterException;

	/**
	 * Set the Disk size limit. The minimum allowed conflict notfication time is
	 * 7minutes.
	 * 
	 * @param diskDurationTime
	 *            in seconds
	 * 
	 * @throws InvalidParameterException
	 *             if diskDurationTime is not Positive
	 */
	public void setDiskEventConflictNotificationTime(int diskDurationTime)
			throws InvalidParameterException;

	/**
	 * @deprecated please use below method 
	 *    {@link #com.nds.epg.system.SystemManager.formatDisk}.
	 * Format the Disk
	 * 
	 * @param partionType
	 *            takes values of com.nds.epg.xtv.settings.DiskPartionType
	 * 
	 * @throws InvalidParameterException
	 *             If diskPartionType is not valid
	 * @throws DiskException
	 *             If Disk Operation fails
	 */
	public void formatDisk(int partionType) throws InvalidParameterException,
			DiskException;

}
