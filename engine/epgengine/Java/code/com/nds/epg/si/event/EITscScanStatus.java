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
 *  File Name           :  EITscScanStatus.java
 *  Author              :  Nitin Soni
 *  Originated          :
 *
 ******************************************************************************
 *
 *
 ******************************************************************************/
package com.nds.epg.si.event;

/**
* <p>
* <code> EITscScanStatus</code> interface defines the list of "Status" and
* "Error code" which can be used to check the status of the EITsc Scan.Task.
* </p>
*/
public interface EITscScanStatus{

    /**
    * Constant to notify that EITsc has got Started
    */
    public static final int EITSC_SCAN_STATUS_STARTED = 0;

    /**
    * Constant to notify that EITsc has got Completed
    */
    public static final int EITSC_SCAN_STATUS_COMPLETED = 1;

    /**
    * Constant to notify that EITsc has got Stopped
    */
    public static final int EITSC_SCAN_STATUS_STOPPED = 2;

    /**
    * Constant to notify that EITsc is in Progress
    */
    public static final int EITSC_SCAN_STATUS_INPROGRESS = 3;

    /**
    * Constant to notify that there is no error while doing EITsc Task
    */
    public static final int EITSC_SCAN_ERR_NO_ERROR = 0;

    /**
    * Constant to notify EITsc Task has been stopped by application
    */
    public static final int EITSC_SCAN_ERR_STOPPED_BY_APP = 1;

    /**
    * Constant to notify EITsc Task has been stopped by middleware
    */
    public static final int EITSC_SCAN_ERR_STOPPED_BY_CORE = 2;
}

