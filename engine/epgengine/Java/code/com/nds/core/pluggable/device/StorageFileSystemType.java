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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  StorageFileSystemType.java	   	        				*
 *  Author              :  Bibin Baby                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Storage Device action items               			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>StorageFileSystemType</code> Interface gives the information about
 * Storage device partition file system type.
 * </p>
 */

public interface StorageFileSystemType {

	/* Storage Device status constants */
    /**
	 * This constant is used when the file system type of the external Storage
	 * device's partition type is unsupported(other than FAT,EXT and EXTFS).
	 * This file system cannot be used for USB Media Playback Functionality.
	 * However it may be used for PVR functionality after formatting the device.
	 */
	public static final byte NONE = 0;

	/**
	 * This constant is used when the file system type of the external Storage
	 * device's partition type is the proprietary XTVFS. This File system is for
	 * PVR functionality.
	 */
	public static final byte XTVFS = 1;

	/**
	 * This constant is used when the file system type of the external Storage
	 * device's partition type is FAT16.This file system may be used for USB
	 * Media Playback Functionality.
	 */
	public static final byte FAT16 = 4;

	/**
	 * This constant is used when the file system type of the external Storage
	 * device's partition type is FAT32.This file system may be used for USB
	 * Media Playback Functionality.
	 */
	public static final byte FAT32 = 5;

	/**
	 * This constant is used when the file system type of the external Storage
	 * device's partition type is EXT2.This file system may be used for USB
	 * Media Playback Functionality.
	 */
	public static final byte EXT2 = 2;

	/**
	 * This constant is used when the file system type of the external Storage
	 * device's partition type is EXT3. This file system may be used for USB
	 * Media Playback Functionality.
	 */
	public static final byte EXT3 = 3;

}
