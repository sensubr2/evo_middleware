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
 *  File Name           :  CACardStatus.java  									*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:17:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * The interface CACardStatus, provides the possible values of the smart card's
 * state.
 */
public interface CACardStatus {

	/**
	 * Indicates that the card is removed.
	 */
	public static final int REMOVED = 0;

	/**
	 * Indicates that the card is ready for operation.
	 */
	public static final int READY = 1;

	/**
	 * Indicates that the card reading failed.
	 */
	public static final int FAILURE = 2;

	/**
	 * Indicates that Invalid card is inserted
	 */
	public static final int INVALID = 3;

	/**
	 * Indicates card is closed due to security reasons.
	 */
	public static final int CLOSED = 4;

	/**
	 * Indicates new card is being prepared and transition is in progress
	 */
	public static final int IN_TRANSITION = 5;

	/**
	 * Indicates card inserted in the slot and in initialisation stage.
	 */
	public static final int INSERTED = 6;
}
