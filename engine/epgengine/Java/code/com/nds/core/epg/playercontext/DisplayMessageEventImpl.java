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
 *  File Name           :  DisplayMessageEventImpl.java                         *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with display message               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.playercontext.DisplayMessageEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.videoguard.CAMessage;

public class DisplayMessageEventImpl extends CADRMStatusEventImpl implements
        DisplayMessageEvent {

    protected DisplayMessageEventImpl() {
        super();
    }

    protected DisplayMessageEventImpl(final int contextID) {
        super(contextID, CAMessage.OVER_AIR_OSD);
    }

    public int getType() {
        return PlayerContextEventType.EVENT_TYPE_CA_OSD_STATUS;
    }
}
