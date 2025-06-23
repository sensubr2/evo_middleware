//[FEATURE_TIME_BASED_BLOCK_START]//
/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.system                                   *
 *  File Name           :  TimeBasedBlockConfigImpl.java                        *
 *  Author              :  Kunal Kishor                                         *
 ****************************************************************************** */
package com.nds.core.epg.system;

import com.nds.epg.system.TimeBasedBlockConfig;

public class TimeBasedBlockConfigImpl implements TimeBasedBlockConfig{

    private boolean enabled;
    private int blockMode;
    private int recurrenceMode;
    private int repeatDayMask;
    private int startTime;
    private int endTime;
    /*
    * Default constructor
    */
    public TimeBasedBlockConfigImpl(){
    enabled = false;
    blockMode = BLOCK_MODE_INVALID;
    recurrenceMode = RECURRENCE_MODE_REPEAT;
    repeatDayMask=0x7F;
    startTime = 0;
    endTime = 0;
    }

    /*
    * (non-JavaDoc)
    * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#getBlockMode()
     */
     public int getBlockMode() {
     return blockMode;
     }

    /*
	 * (non-JavaDoc)
	 * 
	 * @see com.nds.epg.system.TimeBasedBlockConfig#setBlockMode(int)
	 */
    public void setBlockMode(final int mode) {
    blockMode = mode;
    }

    /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#isEnabled()
     */
      public boolean isEnabled() {
      return enabled;
      }

     /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#enable(boolean)
     */
      public void enable(final boolean flag) {
      enabled = flag;
     }

    /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#getRecurrenceMode()
     */
     public int getRecurrenceMode() {
     return recurrenceMode;		
     }

    /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#setRecurrenceMode(int)
     */
     public void setRecurrenceMode(final int mode) {
     recurrenceMode = mode;
     }

    /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#getRecurrenceMode()
     */
     public int getRepeatDays() {
     return repeatDayMask;
     }

    /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#setRecurrenceMode(int)
    */
     public void setRepeatDays(final int days) {
     repeatDayMask = days;
     }

    /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#getStartTime()
    */
     public int getStartTime() {
     return startTime;
     }

     /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#setStartTime(int)
     */
     public void setStartTime(final int time) {
     startTime = time;
     }

     /*
     * (non-JavaDoc)
     * 
     * @see com.nds.epg.system.TimeBasedBlockConfig#getEndTime()
     */
     public int getEndTime() {
     return endTime;
     }

     /*
      * (non-JavaDoc)
      * 
      * @see com.nds.epg.system.TimeBasedBlockConfig#setEndTime(int)
      */
      public void setEndTime(final int time) {
      endTime = time;
      }
}
//[FEATURE_TIME_BASED_BLOCK_END]//
