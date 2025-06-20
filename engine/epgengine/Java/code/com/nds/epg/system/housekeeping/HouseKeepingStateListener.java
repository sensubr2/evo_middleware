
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
* <code> HouseKeepingStatusListener</code> is the listener needs to be implemented by Application to be aware of the scheduled
* house keeping activity.This is only to notify the application about the HouseKeeping status. Housekeeping internally
* runs set of activities, whose status will be notified in seperate listener.
*/
public interface HouseKeepingStateListener{

    /**
    * This method is the callback function to be implemented by Application. This notfies HouseKeeping activity status.
    * 
    * @param housekeepingState
    * 			Housekeeping States are defined in {@link com.nds.epg.system.housekeeping.HouseKeepingState HouseKeepingState} Interface.
    * @see com.nds.epg.system.housekeeping.HouseKeepingActivityState
    */
    public void notifyHouseKeepingState(int housekeepingState);
}

