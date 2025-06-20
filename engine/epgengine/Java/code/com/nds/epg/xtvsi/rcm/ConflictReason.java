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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi.rcm										*
 *  File Name           :  XTVConflictReason.java                        		*
 *  Author              :  Satish Ambati                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with XtvRCM module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Oct 18 2006 19:01:36  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi.rcm;

/**
 * <p>
 * <code>ConflictReason</code> is an interface represents the Conflict reason.
 * </p>
 * This conflict reason will be part at the time immediate conflict type
 * notification through com.nds.epg.xtvsi.rcm.ConflictListener.
 * 
 */
public interface ConflictReason {

	/**
	 * Unknown reason.
	 */
	public static final int UNKNOWN = 0;

	/**
	 * Due to Scheduler change of a recording.
	 */
	public static final int SCHEDULE_CHANGE = 1;

	/**
	 * Due to live tv channel change.
	 */
	public static final int LIVE_CHANNEL_CHANGE = 2;

	/**
	 * Due to a recording about to start.
	 */
	public static final int RECORD_STARTING = 3;

	/**
	 * Due to Software upgrade
	 */
	public static final int SOFTWARE_UPGRADE = 4;
}
