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
 *  Project Name        : Synamedia Core EPG Engine
 *  Task/Module Name    : com.nds.core.epg.diagnostics
 *  File Name           : HDMICecDiagnosticsInfoImpl.java
 *  Author              :
 *  Originated          :
 *  Description         : Implementation for HDMI CEC diagnostics info
 *
 ********************************************************************************/
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.HDMICecDiagnosticsInfo;

/**
 * HDMI CEC diagnostics information implementation.
 */
public class HDMICecDiagnosticsInfoImpl implements HDMICecDiagnosticsInfo {

    private long hdmiCecOpcode;
    private long hdmiCecWriteErrorStatus;

    /**
     * Constructs HDMI CEC diagnostics information implementation.
     *
     * @throws DiagnosticsException when native diagnostics retrieval fails
     */
    public HDMICecDiagnosticsInfoImpl() throws DiagnosticsException {
        this.hdmiCecOpcode = 0;
        this.hdmiCecWriteErrorStatus = 0;
        if (JNI.OK != natGetHDMICecDiagInfo(this)) {
            throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
        }
    }

    public long getHdmiCecOpcode() {
        return this.hdmiCecOpcode;
    }

    public long getHdmiCecWriteErrorStatus() {
        return this.hdmiCecWriteErrorStatus;
    }

    /* Native Functions */
    private static native int natGetHDMICecDiagInfo(HDMICecDiagnosticsInfoImpl data);
}
