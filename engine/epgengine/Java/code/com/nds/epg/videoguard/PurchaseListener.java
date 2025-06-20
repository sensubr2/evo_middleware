/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************
 *                                                                             *
 *  Project Name        :  VMEngine                                            *
 *  Task/Module Name    :  com.nds.epg.videoguard                              *
 *  File Name           :  PurchaseListener.java                               *
 *  Author              :  Devendhiran Subbaiah                                *
 *  Originated          :                                                      *
 *                                                                             *
 *  Description         :                                                      *
 *                      :                                                      *
 *                                                                             *
 *******************************************************************************
 *                                                                             *
 *  Last Modification  (Ref. PVCS for Modification History)                    *
 *  -------------------------------------------------------                    *
 *                                                                             *
 *******************************************************************************/
package com.nds.epg.videoguard;

/**
 * The <CODE>PurchaseListener</CODE> provides an interface for receiving
 * purchase message events. The class that is interested in processing a
 * purchase event implements this interface, and the object created with that
 * class and registration method available in VideoGuard Manager, when the
 * purchase event occurs, notifyPurchaseEvent() method is invoked.
 * 
 * @see PurchaseEvent
 * @see com.nds.epg.videoguard.VideoGuardManager#addPurchaseListener()
 */
public interface PurchaseListener {

	/**
	 * Notify purchase event.
	 * 
	 * @param status
	 *            the purchase status refers to
	 *            com.nds.epg.videoguard.PurchaseStatus
	 *
	 * @param event
	 *            the event {@link com.nds.epg.videoguard.PurchaseEvent}
	 */
	public void notifyPurchaseEvent(PurchaseStatus status, PurchaseEvent event);

}
