/* *******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems               *
 *                                                                               *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                *
 *********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.         *
 * without whose prior written permission its contents must not be published,    *
 * adapted or reproduced in any form or disclosed or issued to any third party.  *
 *********************************************************************************
 *                                                                               *
 *  Project Name        :  VMEngine                                              *
 *  Task/Module Name    :  com.nds.epg.system                                    *
 *  File Name           :  TimeBasedBlockConfig.java                             *
 *  Author              :  Kunal Kishor                                          *
 *                                                                               *
 *  Description         : The time based service blocking feature enables the    *
 *                      : viewer to block all the services from normal viewing   *
 *                      : and play back of recorded contents, for specified time *
 *                        period. If the viewer tunes to any service or tries    *
 *                        to play back a recorded event, a [Blocked] screen is   * 
 *                        is displayed and the viewer must enter the smart card  *
 *                        PIN password to view the service                       *
 ********************************************************************************/

package com.nds.epg.system;

/**
 * <code>TimeBasedBlockConfig</code> interface is used to get or set the
 * Configuration parameter for Time Based Block feature.
 * 
 */
public interface TimeBasedBlockConfig {

    public static final int BLOCK_MODE_INVALID = 0;
    
    public static final int BLOCK_MODE_SERVICE_LOCK = 1;

    public static final int BLOCK_MODE_MASTER_LOCK = 2;

    public static final int RECURRENCE_MODE_REPEAT = 0;

    public static final int RECURRENCE_MODE_ONCE = 1;

      

    public static final int BLOCK_STATE_UNBLOCKED = 0;    

    public static final int BLOCK_STATE_BLOCKED = 1; 
    public static final int SUN_DAY = 0x01;
    public static final int MON_DAY = 0x02;
    public static final int TUE_DAY = 0x04;
    public static final int WED_DAY = 0x08;
    public static final int THU_DAY = 0x010;
    public static final int FRI_DAY = 0x020;
    public static final int SAT_DAY = 0x040;   

    /*
     * Get the time based block Mode
     * 
     * @return BLOCK_MODE_SERVICE_LOCK/BLOCK_MODE_MASTER_LOCK
     */
    public int getBlockMode();

    /*
     * Set the time based block Mode
     * 
     * @param BLOCK_MODE_SERVICE_LOCK/BLOCK_MODE_MASTER_LOCK
     */
    public void setBlockMode(final int mode);

    /*
     * Get the time based block mode status
     * 
     * @return true/false
     */
    public boolean isEnabled();

    /*
     * Set the time based block mode status
     * 
     * @param true/false
     */
    public void enable(final boolean flag);

    /*
     *  Get the time based block recurring mode
     * 
     * @return RECURRENCE_MODE_REPEAT/RECURRENCE_MODE_ONCE
     */
    public int getRecurrenceMode();

    /*
     *  Set the time based block recurring mode
     * 
     * @param RECURRENCE_MODE_DAILY/RECURRENCE_MODE_ONCE
     */
    public void setRecurrenceMode(final int mode);

   /*
     *  Get the time based block recurring mode
     * 
     * @return RECURRENCE_MODE_REPEAT/RECURRENCE_MODE_ONCE
     */
    public int getRepeatDays();

    /*
     *  Set the time based block recurring mode
     * 
     * @param RECURRENCE_MODE_DAILY/RECURRENCE_MODE_ONCE
     */
    public void setRepeatDays(final int days);

    /*
     * Get the time based lock start time
     * 
     * @return time in seconds from mid night
     */
    public int getStartTime();

    /*
     * Set the time based lock start time
     * 
     * @param time in seconds from  mid night
     */
    public void setStartTime(final int time);

    /*
     * Get the time based lock end time
     * 
     * @return time in seconds from 1/1/1970
     */
    public int getEndTime();

    /*
     * Set the time based lock end time
     * 
     * @param time in seconds from 1/1/1970
     */
    public void setEndTime(final int time);

}
