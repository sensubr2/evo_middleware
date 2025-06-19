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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  ProximityEnforcementEvent.java  						*
 *  Author              :  Ruchi D                                      		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Proximity CA event   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ruchid  $$Date:   27 june 2010 23:17:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * The interface ProximityEnforcementEvent, provides the possible event
 * notification for Proximity Enforcement.
 */
public interface ProximityEnforcementEvent {
	/**
	 * The event is posted to clear all the STB Proximity OSD
	 */
	public static final int CLEAR = 0;

	/**
	 * The event is posted when the STB time is later than the “Slave expiration
	 * date/time”.During this time, an OSD is displayed, and viewing is blocked.
	 */
	public static final int SLAVE_EXPIRED = 1;

	/**
	 * This event is posted when the STB time is in “Slave expiration grace
	 * period”,i.e.between the “Slave expiration date/time” – “Slave expiration
	 * grace period” and “Slave expiration date/time”.During this time, an OSD
	 * is shown to a user, but viewing is not blocked.
	 */
	public static final int SLAVE_EXPIRATION_GRACE_PERIOD = 2;

	/**
	 * Verifier checks the match between the Master Card ID stored in its NVRAM
	 * and the value stored in the smart card personal bits.Incase of mismatch
	 * viewing is not allowed and the STB Master card ID mismatched notification
	 * is send
	 */
	public static final int MASTER_CARD_MISMATCH = 3;

	/**
	 * 
	 * This event is posted when Proximity with other STB is failed and STB is
	 * in the Warning period.
	 */
	public static final int PROXIMITY_WARNING_MESSAGE = 4;
	/**
	 * 
	 * This event is posted when Proximity with other STB is failed and STB is
	 * in the Blocking period.
	 */
	public static final int PROXIMITY_ERROR_MESSAGE = 5;

	/**
	 * Method returns the event posted for proximity enforcement
	 * 
	 * @return The proximity event.
	 */
	public int getID();

}
