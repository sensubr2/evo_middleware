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
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.core.epg.playercontext                       *
 *  File Name           :  CAStatusEventImpl.java                               *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with CAStatusEvent                 *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.epg.playercontext;

import com.nds.core.epg.videoguard.CAMessageImpl;
import com.nds.epg.playercontext.CAStatusEvent;
import com.nds.epg.videoguard.CAMessage;

/*The class is abstract, getType() API has to be implemented who extends
    CAStatusEventImpl */
public abstract class CAStatusEventImpl extends PlayerContextEventImpl
        implements CAStatusEvent {

    private int messageNumber;

    protected CAStatusEventImpl() {
        messageNumber = CAMessage.UNKNOWN;
    }

    protected CAStatusEventImpl(final int contextID) {
        super(contextID);
        messageNumber = CAMessage.UNKNOWN;
    }

    protected CAStatusEventImpl(final int contextID, final int messageNumber) {
        super(contextID);
        this.messageNumber = messageNumber;
    }

    public CAMessage getCAMessage() {
        return new CAMessageImpl(messageNumber);
    }
}
