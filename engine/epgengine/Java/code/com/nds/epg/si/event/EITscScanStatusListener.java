/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.si.event
 *  File Name           :  EITscScanStatusListener.java
 *  Author              :  Nitin Soni
 *  Originated          :
 *
 ******************************************************************************
 *
 *
 ******************************************************************************/
 
package com.nds.epg.si.event;

/**
 * <code>EITscScanStatusListener</code> provides an interface to the application
 * to recieve the notification from the Engine when the EIT Scan changes state.
 * This listener will be usefull only when the method startEITscScan() and
 * stopEITscScan() of SIManager has been called.
 */
public interface EITscScanStatusListener{
    /**
     * Can be used to check for success
     */
    public static final int STATUS_SUCCESS = 0;

    /**
     * Can be used to check for failure
     */
    public static final int STATUS_FAILURE = -1;

    /**
     * Callback method through which the Engine notifies the application once
     * the EITsc Scan changes state.
     *
     * @param status
     *        --- will inform whether EITsc Scan was a success or failure
     * @param error
     *        --- will inform whether EITsc Scan has been stopped by App or Core
     */
    public void notifyEITscScanStatus(int status, int error);
}
