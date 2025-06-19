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
 *  File Name           :  ManualRecordSelectDay.java                			*
 *  Author              :  Pradeep R		                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to select the specific day combinations 	*
 *                      :  with various xtv system                              *
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:     $$Date:                                $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface provides the specific days selection for Manual Record.
 */
public interface ManualRecordSelectDay {

	/**
	 * For Manual Record on Sunday.
	 */
	public static final byte SUNDAY = 0x01;
	/**
	 * For Manual Record on Monday.
	 */
	public static final byte MONDAY = 0x02;
	/**
	 * For Manual Record on Tuesday.
	 */
	public static final byte TUESDAY = 0x04;
	/**
	 * For Manual Record on Wednesday.
	 */
	public static final byte WEDNESDAY = 0x08;
	/**
	 * For Manual Record on Thursday.
	 */
	public static final byte THURSDAY = 0x10;
	/**
	 * For Manual Record on Friday.
	 */
	public static final byte FRIDAY = 0x20;
	/**
	 * For Manual Record on Saturday.
	 */
	public static final byte SATURDAY = 0x40;
}
