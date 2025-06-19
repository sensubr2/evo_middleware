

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
* <code> HouseKeepingState </code> interface defines the five different states for any activity.
*/
public interface HouseKeepingState{

    /**
    * <code> CREATED </code> state will be the first state of HouseKeeping activity.
    */
    public static final int CREATED   = 1;

    /**
    * <code> STARTED </code> state will occur only after <code> CREATED </code> state.
    * Will be notified to Application if there is any activity to be performed as part of HouseKeeping.
    */
    public static final int STARTED   = 2;

    /**
    * <code> INPROGRESS </code>state will occur only after <code> STARTED </code>state.
    */
    public static final int INPROGRESS = 3;

    /**
    *<code> FINISHED</code> state notified to Application if there are no further activities to perform.
    */
    public static final int FINISHED  = 4;

    /**
    * <code> CANCELLED </code> state notified to Application if Application cancel all activities of HouseKeeping.
    */
    public static final int CANCELLED = 5;
    /**
	 * <code> WAITING_FOR_HDD_ON </code> state notified to Application if HK
	 * waiting for HDD switch-on.
	 */
	public static final int WAITING_FOR_HDD_ON = 6;

	/**
	 * <code> WAITING_FOR_HDD_OFF </code> state notified to Application if HK
	 * waiting for HDD switch-off.
	 */
	public static final int WAITING_FOR_HDD_OFF = 7;

}
