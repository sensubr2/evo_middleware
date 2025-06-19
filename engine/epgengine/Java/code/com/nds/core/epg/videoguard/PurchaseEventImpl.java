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
 *  Task/Module Name    :  com.nds.core.epg.videoguard                         *
 *  File Name           :  PurchaseEventImpl.java                              *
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
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseEvent;

public class PurchaseEventImpl implements PurchaseEvent {

    public int actionType;

    public int offerId;

    public Purchase purchase;

    protected PurchaseEventImpl() {
        this.actionType = 0;
        this.offerId = 0;
    }

    protected PurchaseEventImpl(final int actionType, final int offerId, final Purchase purchase) {
        this.actionType = actionType;
        this.offerId = offerId;
        this.purchase = purchase;
    }

    public int getPurchaseActionType() {
        return this.actionType;
    }

    public int getOfferID() {
        return this.offerId;
    }

    public Purchase getPurchase() {
        return this.purchase;
    }
}

