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
 *  File Name           :  StreamStateEventImpl.java                            *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with stream state events           *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamType;

public class StreamStateEventImpl extends PlayerContextEventImpl implements
        StreamStateEvent {

    private int streamType;
    private int streamState;

    protected StreamStateEventImpl() {
        super();
        streamType = StreamType.LIVE;
        streamState = StreamState.STREAM_STATE_NONE;
    }

    protected StreamStateEventImpl(final int contextID)
            throws PlayerContextException {
        super(contextID);
        if (JNI.OK != natGetStreamStateEvent(contextID)) {
            throw new PlayerContextException(PlayerContextException.GET_FAILED);
        }
    }

    public int getState() {
        return streamState;
    }

    public int getStreamType() {
        return streamType;
    }

    public int getType() {
        return PlayerContextEventType.EVENT_TYPE_STREAM_STATE;
    }

    private native int natGetStreamStateEvent(int contextID);
}
