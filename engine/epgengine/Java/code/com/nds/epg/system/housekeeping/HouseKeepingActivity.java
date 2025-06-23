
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
* <code> HouseKeepingActivity </code> interface lists down all the activities supported for automatic updates whenever required
* This interface provides methods to control the activity states. The states are defined in {@link com.nds.epg.system.housekeeping.HouseKeepingActivityState} class
* </p>
*/
public interface HouseKeepingActivity{

    /**
    * This method sets the state of the activity to {@link com.nds.epg.system.housekeeping.HouseKeepingActivityState#STARTED}
    * @return 0 if successful.
    */
    public int start();

    /**
    * This method sets the state of the activity to {@link com.nds.epg.system.housekeeping.HouseKeepingActivityState#FINISHED}
    * @return 0 if successful.
    */
    public int finish();

    /**
    * This method sets the state of the activity to {@link com.nds.epg.system.housekeeping.HouseKeepingActivityState#CANCELLED}
    * @return 0 if successful.
    */
    public int cancel();

    /**
    * This method returns the current state of the activity
    * @return int - HouseKeepingActivityState
    */
    public int getCurrentState();
    
}

