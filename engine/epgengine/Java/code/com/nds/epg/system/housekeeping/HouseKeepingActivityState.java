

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
* <code> HouseKeepingActivityState </code> interface defines the five different states for any activity.
*/
public interface HouseKeepingActivityState{

    /**
    * <code> CREATED </code> state will be the first state of any activity. On recieving the notification, application should 
    * change the activity state to <code> STARTED </code>
    */
    public static final int CREATED   = 1;

    /**
    * <code> STARTED </code> state will occur only after <code> CREATED </code> state. After entering this state, application
    * can either change to <code> CANCELLED </code> or <code> FINISHED </code> state
    */
    public static final int STARTED   = 2;

    /**
    * <code> CANCELLED </code> will lead to <code> DESTROYED </code> state which will be taken care by state machine.
    */
    public static final int CANCELLED = 3;

    /**
    *<code> FINISHED</code> will lead to <code> DESTROYED </code> state which will be taken care by state machine. Application
    * should set this state once the activity is finished.
    */
    public static final int FINISHED  = 4;

    /**
    *<code> DESTROYED </code> is the final state of any activity.
    */
    public static final int DESTROYED = 5;
    
    
}
