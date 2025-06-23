
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************/

//[FEATURE_HOUSEKEEPING_START]//

package com.nds.core.epg.system.housekeeping;

import com.nds.epg.system.housekeeping.HouseKeepingActivity;



public class HouseKeepingActivityImpl implements HouseKeepingActivity{

    private int activityId = 0;
    
    public HouseKeepingActivityImpl(final int activityId){
        this.activityId = activityId;
    }
  
    public int start() {
        return natStartActivity(activityId);
        
    }

    public int finish() {
       return natFinishActivity(activityId);
    }

    public int cancel() {
        return natCancelActivity(activityId);
    }

    public int getCurrentState() {
        return natGetCurrentState(activityId);
    }

    private static native int natStartActivity(int activityId);

    private static native int natCancelActivity(int activityId);

    private static native int natFinishActivity(int activityId);

    private static native int natGetCurrentState(int activityId);
    
}

//[FEATURE_HOUSEKEEPING_END]//


