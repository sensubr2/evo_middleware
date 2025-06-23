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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  BookingCommitOptions.java                        	*
 *  Author              :  Ramaraj Bijur                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various XTV SI module        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:54  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * <code>BookingCommitOptions</code> provides the various event booking commit
 * options at the time of commiting the booking session.
 */

public interface BookingCommitOptions {

	/**
	 * Commits only if there is no predicted conflict of any types.
	 */
	public static final int CHECK_ALL_CONFLICT = 1;

	/**
	 * Commits by ignoring all predicted conflict types.
	 */
	public static final int IGNORE_ALL_CONFLICT = 2;

	/**
	 * Commit item even if there is tuner predicted conflict.
	 */
	public static final int IGNORE_TUNER_CONFLICT = 3;

	/**
	 * Commits item even if there is disk predicted conflict.
	 */
	public static final int IGNORE_DISK_CONFLICT = 4;

	/**
	 * Commit without booking an event involved in booking session.
	 */
	public static final int DISCARD_BOOKING = 5;

}
