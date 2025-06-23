/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.system.promo
 *  File Name           :  PromoEventImpl
 *  Author              :  Mohan T
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_PROMO_EX_SUPPORT_START]//
package com.nds.core.epg.system.promo;

import com.nds.epg.system.promo.PromoEvent;

public class PromoEventImpl implements PromoEvent {

    private int event = 0;
    private int promoIndex = 0;
    private byte promoType= 0;

    protected PromoEventImpl(final int event, final int pIndex, final byte type) {
        this.event = event;
        this.promoIndex = pIndex;
        this.promoType = type;
    }

    public int getEvent() {
        return event;
    }

    public int getPromoIndex() {
        return promoIndex;
    }

    public byte getEPGPromoListType() {
        return promoType;
    }

}
//[FEATURE_PROMO_EX_SUPPORT_END]//

