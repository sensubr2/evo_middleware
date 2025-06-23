/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  DRM                                                  *
 *  Task/Module Name    :  com.nds.epg.videoguard                            	*
 *  File Name           :  PurchaseStatusFutureEvent	                        *
 *  Author              :  Bharathi S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with purchase of future event      *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.videoguard;

import com.nds.epg.appbase.Locator;

/**
 * PurchaseStatusFutureEvent provides an interface to the application to get
 * information related to the purchase restriction for the future event.
 * 
 */
public interface PurchaseStatusFutureEvent extends VideoGuardStatusEvent {

	/**
	 * Returns the purchase status from the interface
	 * {@link com.nds.epg.videoguard.PurchaseStatus}
	 * 
	 * @return PurchaseStatus
	 */
	public PurchaseStatus getStatus();

	/**
	 * Returns the locator of the event for which the notification is being
	 * posted
	 * 
	 * @return Locator
	 */
	public Locator getLocator()throws VideoGuardException;

}
