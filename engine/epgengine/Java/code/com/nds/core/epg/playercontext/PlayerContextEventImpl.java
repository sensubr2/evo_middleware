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
 *  File Name           :  PlayerContextEventImpl.java                          *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with Events for contexts           *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;

public abstract class PlayerContextEventImpl implements PlayerContextEvent {

    protected int contextID;

    protected PlayerContextEventImpl() {
        contextID = PlayerContextManagerImpl.CONTEXT_ID_INVALID;
    }

    protected PlayerContextEventImpl(final int contextID) {
        this.contextID = contextID;
    }

    public PlayerContext getPlayerContext() throws PlayerContextException {

        return PlayerContextManager.getInstance().getContext(contextID);
    }

}
