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
 *  File Name           :  CASystemStatusEvent 									*
 *  Author              :  Bharathi S                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with CASystemStatusEvent         	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

/**
 * <code> CASystemStatusEvent interface </code> holds the status updates related
 * to CA System status change.
 */

public interface CASystemStatusEvent extends VideoGuardStatusEvent {

	/**
	 * This notification will be posted to Application with
	 * <code>caSystemChanged</code> call back as a notificationType only if
	 * there is any modification in personal bits.
	 */
	public static final int CA_PERSONAL_BIT_MODIFIED = 1;

	/**
	 * notification for Conditional Access(CA) card configuration
	 */
	public static final int CA_CARD_CONFIGURATION = 2;

	/**
	 * notification for Conditional Access(CA) XTV_SUBSCRIPTION_BIT_MODIFIED
	 * configuration
	 */
	public static final int CA_XTV_SUBSCRIPTION_BIT_MODIFIED = 3;

		/**
	 * This Notification will be posted to Application with
	 * <code>caSystemChanged</code> callback if the Third Party FTA Subscription
	 * is modified.
	 */
	public static final int CA_TP_FTA_SUBSCRIPTION_MODIFIED = 4;

	/**
	 * Method to get the status of CA system changes.
	 * 
	 * Returns the status of the Card {@link #CA_PERSONAL_BIT_MODIFIED}, <br>
	 * {@link #CA_CARD_CONFIGURATION}, {@link #CA_XTV_SUBSCRIPTION_BIT_MODIFIED}
	 * 
	 * @return int
	 */
	public int getStatus();
}
