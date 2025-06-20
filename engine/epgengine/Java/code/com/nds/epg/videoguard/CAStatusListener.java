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
 *  File Name           :  CAStatusListener.java  								*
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
 *  $Revision:   1.5  $$Author:   latishg  $$Date:   Oct 16 2006 15:41:44  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

import com.nds.epg.appbase.Locator;

/**
 * The conditional access system in a set top box allows access to content from
 * security perspective. This deals with the encryption decryption of services
 * and authorization to view them. The conditional access conditions change
 * dynamically based on user authorization levels and user actions. The
 * conditional access status of the box, relating to a current or future event
 * is notified through the <code>CAStatusListener</code> interface.
 * <p>
 * An object that implements this interface is used by an application to receive
 * CA status change events. The CAStatusListener interface is also invoked when
 * purchase inquiry for a future event is made. In this case, the CAStatus
 * object will be null. If the purchase status indicates that purchase
 * information is available the purchase options can be queried from
 * {@link com.nds.epg.videoguard.VideoGuardManager#getPurchaseOptionList(Locator, PurchaseOptionFilter)}
 * </p>
 * 
 * 
 * 
 */
public interface CAStatusListener {
	/**
	 * This method needs to be implemented by the application if it wants to
	 * receive the CA Status notifications from middleware and verifier system.
	 * 
	 * @param caStatus
	 *            - The object representing the current CAStatus. This will be
	 *            null if the notification is for the future event.
	 * @param purchaseStatus
	 *            - to determine if the purchase information is available or
	 *            not.
	 * @see com.nds.epg.videoguard.PurchaseStatus
	 * @param locator
	 *            - the locator of the event for which the notification is being
	 *            posted
	 * @param notificationType
	 *            - integer denoting whether the notification is for current or
	 *            for future event.
	 * @see com.nds.epg.videoguard.CANotificationType
	 * 
	 */
	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			Locator locator, int notificationType);
}