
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
* <code> HouseKeepingActivityListener</code> is the listener needs to be implemented by Application to be aware of the scheduled
* house keeping activity. On receiving the notification, application should take appropriate action to initiate/finish the activity
*/
public interface HouseKeepingActivityListener{

    /**
    * this method is the callback function to be implemented by Application. This notfies about the scheduled activity and its status.
    * @param int - activityId defined in {@link com.nds.epg.system.housekeeping.HouseKeepingActivity} interface
    * @param int - activityState defined in {@link com.nds.epg.system.housekeeping.HouseKeepingActivityState} interface
    */
    public void notifyActivityStatus(int activityId, int activityState);
}

