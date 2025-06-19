//[FEATURE_HEADEND_PURCHASE_HISTORY_START]//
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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi                              *
 *  File Name           :  PurchaseHistoryStatusImpl.java                      *
 *  Author              :  Gokulakrishnanr                                     *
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

package com.nds.core.epg.xtvsi;

import com.nds.core.epg.videoguard.PurchaseStatusImpl;
import com.nds.epg.xtvsi.PurchaseHistoryStatus;

/*
 * The Interface PurchaseHistoryStatus.
 */
public class PurchaseHistoryStatusImpl extends PurchaseStatusImpl implements
		PurchaseHistoryStatus {

	protected PurchaseHistoryStatusImpl(final int status, final int reasonCode) {
		super(status, reasonCode);
	}
}
//[FEATURE_HEADEND_PURCHASE_HISTORY_END]//
