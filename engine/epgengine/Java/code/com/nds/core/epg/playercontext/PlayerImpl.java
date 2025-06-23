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
 *  File Name           :  PlayerImpl.java                                      *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with player                        *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.Player;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;

public class PlayerImpl implements Player {

    private static final int INVALID_XCONNECTION = 0xFFFF;

    private int contextID;
    private int xConnection;

    protected PlayerImpl() {
        contextID = PlayerContextManagerImpl.CONTEXT_ID_INVALID;
        xConnection = INVALID_XCONNECTION;
    }

    protected PlayerImpl(final int contextID) throws PlayerContextException {
        if (natGetPlayer(contextID) != JNI.OK) {
            throw new PlayerContextException(PlayerContextException.GET_FAILED);
        }
    }

    protected int getXConnection() {
        return xConnection;
    }

    public PlayerContext getPlayerContext() throws PlayerContextException {

        return PlayerContextManager.getInstance().getContext(this.contextID);

    }

    private native int natGetPlayer(int contextID);

}
