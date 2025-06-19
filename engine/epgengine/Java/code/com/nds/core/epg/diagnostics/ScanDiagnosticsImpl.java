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
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  com.nds.core.epg.diagnostics
 *  File Name               :  ScanDiagnosticsImpl.java
 *  Author                  :  Nitin Soni
 *  Originated              :
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.ScanDiagnostics;


/**
 * The <code>ScanDiagnosticsImpl</code> interface provides methods to get the
 * Scan Related diagnostics information.<br>
 * </br>
 */
public final class ScanDiagnosticsImpl implements ScanDiagnostics{

    /**
     * This method can be used to get End Time of Last Successful Scan.
     * Scanned time will be in UTC format, Seconds from 1-1-1970.
     *
     * @param Type of Scan. [SERVICE_SCAN Or EIT_SCAN]
     *
     * @return Last scan time of requested ScanType.
     *         Returns JNI.ERROR in case requested diagnostics information is not available.
     *
     */
    public int getLastScanTime(final byte scanType)
    {
        int scanTime = JNI.ERROR;
        
        scanTime = natGetLastScanTime(scanType);

        return scanTime;
    }

    private static native int natGetLastScanTime(int scanType);
}

