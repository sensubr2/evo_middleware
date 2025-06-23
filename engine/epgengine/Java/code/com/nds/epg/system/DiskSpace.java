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
 *  File Name           :  DiskSpace.java                   				*
 *  Author              : Bharathi S                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv disk utilites    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************

 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;


/**
 * DiskSpace is the interface to get Disk Space related information. DiskSpace
 * Object is obtained from {@link DiskControl#getDiskSpace(int)}.DiskSpace
 * object is created based on different partition type{@link DiskPartitionType}
 */
public interface DiskSpace {
	/**
	 * Method to get Full disk size
	 * 
	 * @return full disk size (KB)<br>
	 *         Note: Full disk size should not be cached as Hard disks can be
	 *         plugged-in dynamically incase of DVRLite.
	 */
	public int getFullSize();

	/**
	 * Method to get Used disk size
	 * 
	 * @return used disk size (KB)
	 * 
	 */
	public int getUsedSize();

	/**
	 * Method to get Free disk size
	 * 
	 * @return free disk size (KB)
	 */
	public int getFreeSize();

	/**
	 * Method to get Estimated disk size of Booked programs. This is applicable
	 * for USER partition type only.
	 * 
	 * @return estimated disk size (KB)
	 * 
	 */
	public int getEstimatedSize();

	/**
	 * Method to get Free disk size by adding the marked to delete(ghost) events
	 * size. This is applicable for USER partition type only.
	 * 
	 * @return actual free disk size (KB) <br>
	 *         Note: Actual Free disk size will not be part of DiskSpace object.
	 *         It is a native call to fetch Actual Free disk size.
	 * @throws DiskException
	 *             if Disk Operation Fails throw
	 *             {@link DiskException#GET_FAILED}
	 */
	public int getActualFreeSize() throws DiskException;

	/**
	 * Method to get Full disk duration
	 * 
	 * @return full disk duration (sec)
	 */
	public int getFullDuration();

	/**
	 * Method to get Used disk duration
	 * 
	 * @return used disk duration (sec)
	 */
	public int getUsedDuration();

	/**
	 * Method to get Free disk duration
	 * 
	 * @return free disk duration (sec)
	 */
	public int getFreeDuration();

	/**
	 * Method to get Estimated disk duration of all Booked programs. This is
	 * applicable for USER partition type only.
	 * 
	 * @return estimated disk duration (sec)
	 */
	public int getEstimatedDuration();

    /**
     * Method to get disk size of all downloaded events
     * 
     * @return downloaded disk size (KB)
     * @throws DiskException
     *             if Disk Operation Fails throw
     *             {@link DiskException#GET_FAILED}
     */
    public int getDownloadedDiskSize() throws DiskException;    

}