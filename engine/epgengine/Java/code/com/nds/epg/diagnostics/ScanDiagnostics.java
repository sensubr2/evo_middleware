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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name	    :  com.nds.epg.diagnostics
 *  File Name           	:  ScanDiagnostics.java
 *  Author              	:  Nitin Soni
 *  Originated          	:
 *
 ******************************************************************************
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;


/**
 * The <code>ScanDiagnostics</code> interface provides methods to get the
 * Scan Related Diagnostics information.<br>
 * </br>
 */
public interface ScanDiagnostics {

    /**
     * Scan Type - Service Scan
     */
    public static final byte SERVICE_SCAN = 0;

    /**
     * Scan Type - EIT Scan
     */
    public static final byte EIT_SCAN = 1;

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
    public int getLastScanTime(byte scanType);
}

