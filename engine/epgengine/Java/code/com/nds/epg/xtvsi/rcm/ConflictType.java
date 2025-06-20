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
 *  Task/Module Name    :  com.nds.epg.xtvsi.rcm								*
 *  File Name           :  ConflctType.java                   				    *
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:35:06  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi.rcm;

/**
 * <p>
 * <code>ConflictType</code> is an interface represents the Conflict type.
 * </p>
 * 
 * <p>
 * <code>ConflictType</code> is an interface provides methods to get the
 * Conflict information.
 * </p>
 */
public interface ConflictType {

	public static final int NONE = 0;

	/**
	 * Immidiate tuner conflict(includes all tuner related conflicts).
	 */
	public static final int TUNER_IMMEDIATE = 1;

	/**
	 * Predicted tuner conflict when an event is booked for record/remind.
	 */
	public static final int TUNER_PREDICTED = 2;

	/**
	 * Immediate disk conflict when there is low disk space.
	 * <p>
	 * This conflict is notified to application, only if Disk deletion mode is
	 * WARNING or MANUAL.
	 * </p>
	 */
	public static final int DISK_IMMEDIATE = 3;

	/**
	 * Predicted low disk space conflict when an event is booked for record.
	 */
	public static final int DISK_PREDICTED = 4;

	/**
	 * Predicted tuner conflict when ans event is booked for REMIND for same starttime.
	 */
	public static final int TUNER_PREDICTED_STARTTIME_REMINDERS = 5;

	/**
	 * Predicted the conflict whether an event from the network quota can be moved
	 * to the user quota. A conflict arises if lack of user quota space.
	 */
	public static final int DISK_SAVE = 6;
}
