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
 *  File Name           :  UnknownCASEventImpl.java                             *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with UnknownCASEvent               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.UnknownCASEvent;
import com.nds.epg.videoguard.CAMessage;

public class UnknownCASEventImpl extends CADRMStatusEventImpl implements
        UnknownCASEvent {

    private int[] unknownCASystemIDs;

    protected UnknownCASEventImpl() {
        super();
    }

    protected UnknownCASEventImpl(final int contextID)
            throws PlayerContextException {
        super(contextID, CAMessage.UNKNOWN_CA_SYSTEM_ID);
        if (JNI.OK != natGetUnknowCASStatus(contextID)) {
            throw new PlayerContextException(PlayerContextException.GET_FAILED);
        }
    }

    public int[] getUnknownCASystemId() throws PlayerContextException {
        if (null == unknownCASystemIDs || unknownCASystemIDs.length <= 0) {
            throw new PlayerContextException(PlayerContextException.GET_FAILED);
        }
        return unknownCASystemIDs;
    }

    public int getType() {
        return PlayerContextEventType.EVENT_TYPE_CA_UNKNOWN_CAS_STATUS;
    }

    private static native int natGetUnknowCASStatus(int contextID);

}
