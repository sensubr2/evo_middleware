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
 *  File Name           :  SignalStatusEventImpl.java                           *
 *  Author              :  Tuttu Sunny                                          *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with signal status                 *
 *                      :                                                       *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.SignalStatusEvent;
import com.nds.epg.system.transportstream.TunerStatus;

public class SignalStatusEventImpl extends PlayerContextEventImpl implements
        SignalStatusEvent {

    private int signalStatus;

    protected SignalStatusEventImpl() {
        signalStatus = TunerStatus.NOT_AVAILABLE;
    }

    protected SignalStatusEventImpl(final int contextID)
            throws PlayerContextException {
        super(contextID);
        if (JNI.OK != natGetSignalStatus(contextID)) {
            throw new PlayerContextException(PlayerContextException.GET_FAILED);
        }
    }

    public int getType() {
        return PlayerContextEventType.EVENT_TYPE_SIGNAL_STATUS;
    }

    public int getStatus() {
        return signalStatus;
    }

    private native int natGetSignalStatus(int contextID);
}
