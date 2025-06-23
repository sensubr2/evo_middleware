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
 *  File Name           :  PurchaseEvent.java                                  *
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
 * The Interface PurchaseEvent.
 */
public interface PurchaseEvent {

	/**
	 * Gets the offer id.
	 * 
	 * @return the offer id
	 */
	public int getOfferID();

	/**
	 * Gets the purchase action type.
	 * 
	 * @return the purchase action type, the way of purchase done, <br>
	 *         Head end purchase {@link PurchaseActionType#HEAD_END_PURCHASE} or <br>
	 *         regular purchase for view and record
	 *         {@link PurchaseActionType#VIEW_ONLY} or <br>
	 *         regular purchase for view
	 *         {@link PurchaseActionType#VIEW_AND_TAPE} or <br>
	 *         playable condition reaches for a download event
	 *         {@link PurchaseActionType#SILENT_PURCHASE_WHEN_PLAYABLE} or <br>
	 *         when EMM Retry scenario occurs
	 *         {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EMM_RETRY} or <br>
	 *         when EPG initiated purchase
	 *         {@link PurchaseActionType#SILENT_PURCHASE_WHEN_EPG_REQUEST}
	 */
	public int getPurchaseActionType();

	/**
	 * Gets the purchase data. Purchase object will be available only on
	 * successful notification, else NULL object will be returned.
	 * 
	 * @return the purchase object
	 */
	public Purchase getPurchase();
}

