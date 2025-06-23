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
 *  Task/Module Name    :  com.nds.core                 		*
 *  File Name           :  DeviceErrorReason.java	   	        					*
 *  Author              :  Pradeep R                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device error reasons               							*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core;

/**
 * <p>
 * <code>DeviceErrorReason</code> Interface gives the information about the reason
 * for error on the device. This interface is common for error reasons due to PVR
 * initialization or could be an error for a particular pluggable device which was
 * used for non PVR purposes. Currently only PVR related errors are defined.
 * </p>
 */

public interface DeviceErrorReason {

	/* Generic device failure constants */	
	   
    /**
     * Device failed due to reasons other than what are mentioned below. 
     * It can happen when the exact reason for failure could not be retrieved
     */
    public static final int UNKNOWN       = 0xffff;   
    
    /**
     * Device has not failed 
     */
    public static final int NONE       = 0;
    
    /* Disk failure for PVR related constants */
    
    /**
     * Disk failed because of operation failure
     */
    public static final int DISK_FAIL_OPERATION_FAILURE = 1;
    
    /**
     * Disk failed of wrong function parameters
     */
    public static final int DISK_FAIL_WRONG_FUNCTION_ARGUMENT = 2;
    
    /**
     * Disk failed because of wrong drive or no valid disk present
     */
    public static final int DISK_FAIL_WRONG_DRIVE_OR_INVALID_DISK = 3;
    
    /**
     * Disk failed of directory structure corrupted
     */
    public static final int DISK_FAIL_BAD_DIRECTORY_STRUCTURE = 4;
    
    /**
     * Disk failed of hardware error
     */
    public static final int DISK_FAIL_HARDWARE = 5;
    
    /**
     * Disk failed of partition table error
     */
    public static final int DISK_FAIL_PARTITION_TABLE = 6;
}
