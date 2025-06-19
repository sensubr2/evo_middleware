/* ******************************************************************************
 *           Copyright (c) 2011       : NDS                                     *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  PurchaseHistoryListener.java                         *
 *  Author              :  Gokulakrishnanr                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :                                                       *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.xtvsi;


/**
 * The listener interface for receiving history status and history message
 * events. The class that is interested in processing a history event implements
 * this interface, and the object created with that class and registered using
 * {@link XTVManager#addPurchaseHistoryListener(PurchaseHistoryListener)}
 * method. When the history event occurs,
 * {@link PurchaseHistoryListener#notifyHistoryEvent(PurchaseHistoryStatus, PurchaseHistoryEvent)}
 * method is invoked.
 *
 * @see PurchaseHistoryEvent
 * @see com.nds.epg.xtvsi.XTVManager#requestHistory(HistoryInfoFilter)
 */

public interface PurchaseHistoryListener {

	/**
	 * NotifyHistory event.
	 *
	 * @param status
	 *            the history request status
	 * @param event
	 *            the purchase history event
	 */
	public void notifyHistoryEvent(PurchaseHistoryStatus status,
			PurchaseHistoryEvent event);
}