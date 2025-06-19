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
 *  File Name           :  PurchaseStatusImpl.java                             *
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

import com.nds.epg.videoguard.PurchaseStatus;

public class PurchaseStatusImpl implements PurchaseStatus {

    private int status;

    private int reason;

    protected PurchaseStatusImpl() {
        this.status = NONE;
        this.reason = NONE;
    }

    protected PurchaseStatusImpl(final int status, final int reasonCode) {
        this.status = status;
        this.reason = reasonCode;
    }

    public int getStatus() {
        return status;
    }

    public void setStatus(final int purchaseStatus) {
        status = purchaseStatus;
    }

    public int getReasonCode() {
        return reason;
    }

    public void setReasonCode(final int reasonCode) {
        reason = reasonCode;
    }
}

