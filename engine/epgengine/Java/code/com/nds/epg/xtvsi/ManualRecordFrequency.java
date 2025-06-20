/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  ManualRecordFrequency.java                			*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   surendras  $$Date:   Jun 04 2007 23:10:30  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface provides the Manual Record Frequency values.
 */
public interface ManualRecordFrequency {

	/**
	 * For Manual Record only Once.
	 */
	public static final int ONCE = 0;

	/**
	 * For Manual Record Recurrence only Once in a Week like on MONDAY or
	 * WEDNESDAY.
	 */
	public static final int WEEKLY = 1;

	/**
	 * For Manual Record Recurrence from MONDAY to FRIDAY.
	 */
	public static final int MONDAY_TO_FRIDAY = 2;

	/**
	 * For Manual Record Recurrence from SUNDAY to THURSDAY.
	 */
	public static final int SUNDAY_TO_THURSDAY = 3;

	/**
	 * For Manual Record Recurrence Daily(MONDAY to SUNDAY).
	 */
	public static final int DAILY = 4;

	/**
	 * For Manual Record Recurrence Weekends
	 */
	public static final int WEEKEND = 5;

	/**
	 * For Manual Record Recurrence for selected days.
	 */
	public static final int SELECT_DAYS = 6;
}
