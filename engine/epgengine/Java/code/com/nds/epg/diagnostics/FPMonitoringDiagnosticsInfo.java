/*****************************************************************************
 *  Copyright (c) 2026  : SYNAMEDIA
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************/
package com.nds.epg.diagnostics;

/**
 * The <code>FPMonitoringDiagnosticsInfo</code> interface provides methods to
 * retrieve FP monitoring diagnostics values.
 */
public interface FPMonitoringDiagnosticsInfo {

    /**
     * Returns whether FP monitoring is currently active.
     *
     * When this method returns {@code false}, the application ignores the
     * values returned by the other getters.
     *
     * @return {@code true} if FP monitoring is enabled, {@code false} otherwise.
     */
    public boolean getFpMonitorControl();

    /**
     * Returns the minimum overt FP reception time (MTR) in minutes.
     * Consumers should use {@link #getFpMonitorControl()} to determine whether
     * this value is applicable; when monitoring is inactive the underlying layer
     * may still return a previously configured value.
     *
     * @return the minimum overt FP reception time, in minutes.
     */
    public int getMinOvertFPReceptionTime();

    /**
     * Returns the sanction threshold time (TT) in minutes.
     * Consumers should use {@link #getFpMonitorControl()} to determine whether
     * this value is applicable; when monitoring is inactive the underlying layer
     * may still return a previously configured value.
     *
     * @return the threshold time, in minutes.
     */
    public int getThresholdTime();

    /**
     * Returns the auto-tune timeout (TOT) in seconds.
     * Consumers should use {@link #getFpMonitorControl()} to determine whether
     * this value is applicable; when monitoring is inactive the underlying layer
     * may still return a previously configured value.
     *
     * @return the auto-tune time, in seconds.
     */
    public int getAutoTuneTime();

    /**
     * Returns the last FP sanction time as a UTC timestamp.
     * The value is {@code 0} until a sanction event has occurred (informational).
     * Consumers should use {@link #getFpMonitorControl()} to determine whether
     * this value is applicable; when monitoring is inactive the underlying layer
     * may still return a previously persisted timestamp.
     * This value is exposed as an {@code int} to match the EPG-side API usage.
     *
     * @return the last sanction time (UTC).
     */
    public int getLastSanctionAnsiTime();
}
