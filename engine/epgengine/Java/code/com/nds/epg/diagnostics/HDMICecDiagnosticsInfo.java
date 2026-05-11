 /*****************************************************************************
 *  Copyright (c) 2026  : SYNAMEDIA
 *
 *  P R O P R I E T A R Y	  &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name		: Synamedia Core EPG Engine
 *  Task/Module Name	: com.nds.epg.diagnostics
 *  File Name			: HDMICecDiagnosticsInfo.java
 *  Author 				:
 *  Originated 			:
 *  Description			: Interface for HDMI CEC diagnostics
 *
 ********************************************************************************/
package com.nds.epg.diagnostics;

/**
 * The <code>HDMICecDiagnosticsInfo</code> interface provides methods to get
 * all the diagnostics information related to HDMI CEC communication.
 */
public interface HDMICecDiagnosticsInfo {

    /* HDMI CEC Opcode Constants */

    /** HDMI CEC Opcode: None - No opcode */
    public static final int HDMI_CEC_DIAG_OPCODE_NONE = 0;

    /** HDMI CEC Opcode: Active Source */
    public static final int HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE = 1;

    /** HDMI CEC Opcode: Inactive Source */
    public static final int HDMI_CEC_DIAG_OPCODE_INACTIVE_SOURCE = 2;

    /** HDMI CEC Opcode: Image View On */
    public static final int HDMI_CEC_DIAG_OPCODE_IMAGE_VIEW_ON = 3;

    /** HDMI CEC Opcode: Standby */
    public static final int HDMI_CEC_DIAG_OPCODE_STANDBY = 4;

    /* HDMI CEC Write Error Status Constants */

    /** HDMI CEC Write Error Status: None - No error occurred */
    public static final int HDMI_CEC_DIAG_WRITE_ERROR_STATUS_NONE = 0;

    /** HDMI CEC Write Error Status: Timeout - Write operation timed out */
    public static final int HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT = 1;

    /** HDMI CEC Write Error Status: Host Unreachable - Host is unreachable */
    public static final int HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE = 2;

    /** HDMI CEC Write Error Status: Unknown - Unknown error occurred */
    public static final int HDMI_CEC_DIAG_WRITE_ERROR_STATUS_UNKNOWN = 3;

    /**
     * Get the HDMI CEC opcode
     *
     * @return a long value denoting the HDMI CEC opcode
     */
    public long getHdmiCecOpcode();

    /**
     * Get the HDMI CEC write error status
     *
     * @return a long value denoting the HDMI CEC write error status
     */
    public long getHdmiCecWriteErrorStatus();
}
