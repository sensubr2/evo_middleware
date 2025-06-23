/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :  
 *  File Name           :  DLNADeviceAuthErrorCode.java
 *  Author              :  Pramod Mohan
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
package com.nds.core.dlna;

/**
 * Interface to provide the constants used DLNA device status.
 */

public interface DLNADeviceAuthErrorCode {

    /**
     * Constant to indicate error reason for DLNA device authentication failure.
     */

    public static final int DLNA_DEVICE_STATUS_ERROR = 4;
    public static final int DLNA_DEVICE_STATUS_USER_CREDENTIALS_ERROR = 5;
    public static final int DLNA_DEVICE_STATUS_COMMUNICATION_ERROR = 6;
    public static final int DLNA_DEVICE_STATUS_INVALID_CREDENTIALS_ERROR = 7;
    public static final int DLNA_DEVICE_STATUS_SEC_DEVICE_ERROR = 8;
    public static final int DLNA_DEVICE_STATUS_DEVICE_PROBLEM_ERROR = 9;
    public static final int DLNA_DEVICE_STATUS_NUM_OF_DEVICES_EXCEED_ERROR = 10;
    public static final int DLNA_DEVICE_STATUS_SECURITY_ERROR = 11;
    public static final int DLNA_DEVICE_STATUS_TIMEOUT_ERROR = 12;
    public static final int DLNA_DEVICE_STATUS_SERVER_ERROR = 13;
    public static final int DLNA_DEVICE_STATUS_OUT_OF_RESOURCE = 14;
    public static final int DLNA_DEVICE_STATUS_SERVER_BUSY = 15;
    public static final int DLNA_DEVICE_STATUS_UNKNOWN_ERROR = 16;
}

