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
 *  File Name           :  PurchaseActionTypoe.java                            *
 *  Author              :  Gokulakrishnanr		                               *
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
 * The Interface contains PurchaseActionType's constant values.
 */
public interface PurchaseActionType {
	/** Type of the purchase, Unknown */
	public static final int UNKNOWN = 0x00;

	/** Type of the purchase, regular purchase for view. */
	public static final int VIEW_ONLY = 0x01;

	/** Type of the purchase, regular purchase for view and record. */
	public static final int VIEW_AND_TAPE = 0x02;

	/** Type of the purchase, PPV. */
	public static final int PPV = 0x03;
	
	/** Type of the purchase, through Head End. */
	public static final int HEAD_END_PURCHASE = 0x04;
	
	/**
	 * Type of the purchase, through normal playable condition. Purchase done by
	 * Engine when the PPC notification comes for enough content to play. This
	 * will be active only if the purchase done from Engine(if PDL IPPV silent
	 * purchase feature is supported).
	 */
	public static final int SILENT_PURCHASE_WHEN_PLAYABLE = 0x05;

	/**
	 * Type of the purchase, through EMM Retry. Purchase done by Engine when EMM
	 * received for the already failed event. This will be active only if the
	 * purchase done from Engine(if PDL IPPV silent purchase feature is
	 * supported).
	 */
	public static final int SILENT_PURCHASE_WHEN_EMM_RETRY = 0x06;

	/**
	 * Type of the purchase, through EPG Request. Purchase done by Engine when
	 * EPG called the purchase process through
	 * {@link com.nds.epg.videoguard.VideoGuardManager#initiateSilentPurchaseProcess}
	 * before trying to play a non-purchased event. This will be active only if
	 * the purchase done from Engine(if PDL IPPV silent purchase feature is
	 * supported).
	 */
	public static final int SILENT_PURCHASE_WHEN_EPG_REQUEST = 0x07;

	/**
	 * Type of the purchase, through Head End directly from MW, not through
	 * verifier.
	 */
	public static final int HEP = 0x08;

}