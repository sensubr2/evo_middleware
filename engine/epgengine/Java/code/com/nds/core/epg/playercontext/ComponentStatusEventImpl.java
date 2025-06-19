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
 *  File Name           :  ComponentStatusEventImpl.java                        *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with component status              *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.ComponentStatusEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;

public class ComponentStatusEventImpl extends PlayerContextEventImpl implements
        ComponentStatusEvent {

    private int componentType;
    private int componentStatus;

    protected ComponentStatusEventImpl() {
        componentType = 0;
        componentStatus = 0;
    }

    protected ComponentStatusEventImpl(final int contextID,
            final int componentType) throws PlayerContextException {
        super(contextID);
        if (JNI.OK != natGetComponentStatus(contextID, componentType)) {
            throw new PlayerContextException(PlayerContextException.GET_FAILED);
        }
    }

    public int getType() {
        return PlayerContextEventType.EVENT_TYPE_COMPONENT_STATUS;
    }

    public int getComponentStatus() {
        return componentStatus;
    }

    public int getComponentType() {
        return componentType;
    }

    private native int natGetComponentStatus(int contextID, int componentType);
}
