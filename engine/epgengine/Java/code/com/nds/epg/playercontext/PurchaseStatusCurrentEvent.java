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
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  PurchaseStatusCurrentEvent.java                       *
 *  Author              :  Bharathi S                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with purchase status of current event                 *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

import com.nds.epg.appbase.Locator;
import com.nds.epg.videoguard.PurchaseStatus;

/**
 * PurchaseStatusCurrentEvent provides an interface to the application to get
 * information related to the purchase restriction for the current event
 * 
 */
public interface PurchaseStatusCurrentEvent extends CADRMStatusEvent {

	/**
	 * Returns the purchase status from the interface
	 * {@link com.nds.epg.videoguard.PurchaseStatus}
	 * 
	 * @return PurchaseStatus
	 * @throws PlayerContextException 
	 */
	public PurchaseStatus getStatus() throws PlayerContextException;

	/**
	 * Returns the locator of the event for which the notification is being
	 * posted
	 * 
	 * @return Locator
	 * @throws PlayerContextException
	 */
	public Locator getLocator() throws PlayerContextException;

}
