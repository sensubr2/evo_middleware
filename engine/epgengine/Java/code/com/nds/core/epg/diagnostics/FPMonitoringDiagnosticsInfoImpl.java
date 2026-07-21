/*****************************************************************************
 *  Copyright (c) 2026  : SYNAMEDIA
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************/
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.FPMonitoringDiagnosticsInfo;

/**
 * FP monitoring diagnostics information implementation.
 */
public class FPMonitoringDiagnosticsInfoImpl implements FPMonitoringDiagnosticsInfo {

    private boolean fpMonitorControl;
    private int minOvertFPReceptionTime;
    private int thresholdTime;
    private int autoTuneTime;
    private int lastSanctionAnsiTime;

    public FPMonitoringDiagnosticsInfoImpl() throws DiagnosticsException {
        this.fpMonitorControl = false;
        this.minOvertFPReceptionTime = 0;
        this.thresholdTime = 0;
        this.autoTuneTime = 0;
        this.lastSanctionAnsiTime = 0;

        if (JNI.OK != natGetFPMonitorDiagInfo(this)) {
            throw new DiagnosticsException(DiagnosticsException.OPERATION_FAILED);
        }
    }

    public boolean getFpMonitorControl() {
        return this.fpMonitorControl;
    }

    public int getMinOvertFPReceptionTime() {
        return this.minOvertFPReceptionTime;
    }

    public int getThresholdTime() {
        return this.thresholdTime;
    }

    public int getAutoTuneTime() {
        return this.autoTuneTime;
    }

    public int getLastSanctionAnsiTime() {
        return this.lastSanctionAnsiTime;
    }

    private static native int natGetFPMonitorDiagInfo(FPMonitoringDiagnosticsInfoImpl data);
}
