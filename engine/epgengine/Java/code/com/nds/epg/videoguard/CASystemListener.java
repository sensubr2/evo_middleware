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
 *  File Name           :  CASystemListener.java  								*
 *  Author              :  Saravana		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with  CA system changes          	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * An object that implements this interface is used by an application to receive
 * notifications for any changes in the smart card configuration or if personal
 * bits are modified in the smart card.
 *
 */
public interface CASystemListener {

	/**
	 * This notification will be posted to Application with
	 * <code>caSystemChanged</code> call back as a notificationType only if
	 * there is any modification in personal bits.
	 */
	public static final int CA_PERSONAL_BIT_MODIFIED = 1;

	/** notification for Conditional Access(CA) card configuration */
	public static final int CA_CARD_CONFIGURATION = 2;

	 /** notification for Conditional Access(CA) XTV_SUBSCRIPTION_BIT_MODIFIED configuration */
	public static final int CA_XTV_SUBSCRIPTION_BIT_MODIFIED = 3;

	/**
	 * This Notification will be posted to Application with <code>caSystemChanged</code>
	 * callback if the Third Party FTA Subscription is modified.
	 */
	public static final int CA_TP_FTA_SUBSCRIPTION_MODIFIED = 4;


	/**
	 * This notification method needs to be implemented by the application if it
	 * wants to receive the notification from Engine for CA system configuration
	 * change.
	 *
	 * @param notificationType
	 *            - integer denoting what the notification is for. It will be
	 *            one among below:
	 *            {@link com.nds.epg.videoguard.CASystemListener#CA_PERSONAL_BIT_MODIFIED}
	 *            or
	 *            {@link com.nds.epg.videoguard.CASystemListener#CA_CARD_CONFIGURATION }
	 *            or
	 *            {@link com.nds.epg.videoguard.CASystemListener#CA_XTV_SUBSCRIPTION_BIT_MODIFIED}
	 *            or
	 *            {@link com.nds.epg.videoguard.CASystemListener#CA_TP_FTA_SUBSCRIPTION_MODIFIED}
	 */
	public void caSystemChanged(int notificationType);
}
