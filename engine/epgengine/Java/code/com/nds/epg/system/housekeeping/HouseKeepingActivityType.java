
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************/
package com.nds.epg.system.housekeeping;

/**
* <p>
* <code> HouseKeepingActivity Type</code> interface lists down all the activities supported for automatic updates whenever required
* The states are defined in {@link com.nds.epg.system.housekeeping.HouseKeepingActivityState} class
* </p>
*/
public interface HouseKeepingActivityType{

    /**
    * Constant for Service scan and storage activity
    */
    public static final int SERVICE_SCAN_AND_STORE = 1;

    /**
    * Constant defined for EIT scan activity
    */
    public static final int EIT_SCAN = 2;

    /**
    * Constant defined for EMM monitoring activity
    */
    public static final int EMM_MONITORING = 3;

    /**
    * Constant defined for EIT Storage activity
    */
    public static final int EIT_STORAGE = 4;

    /**
    * Constant defined for Multi Frequency Network Scan
    */
    public static final int MULTI_FREQUENCY_NETWORK_SCAN = 5;

    /**
    * Constant defined for Service Group Discovery
    */
    public static final int SERVICE_GROUP_DISCOVERY = 6;

    /**
    * Constant defined for Application storage.
    */
    public static final int APPLICATION_STORAGE = 7;

}

