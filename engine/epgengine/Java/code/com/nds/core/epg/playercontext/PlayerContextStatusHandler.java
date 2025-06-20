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
 *  File Name           :  PlayerContextStatusHandler.java                      *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Handler function for all player context notification *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;

public final class PlayerContextStatusHandler {

    private static PlayerContextStatusHandler playerContextCallBack = null;

    private Vector notifyPlayerContextEventList = null;
    private int handlerState;

    public void event(final int contextID, final int eventType) {

        PlayerContextEvent playerContextEvent = null;

        try {
            final PlayerContext playerContext = PlayerContextManager
                    .getInstance().getContext(contextID);
            playerContextEvent = playerContext.getCurrentStatus(eventType);
        } catch (PlayerContextException e) {
            e.printStackTrace();
        }

        if (null != playerContextEvent) {
        	handlerState = AbstractListenerUtil.STATE_ACTIVE;
            for (int i = 0; i < notifyPlayerContextEventList.size(); i++) {
                /*
                 * Notify the EPG only if the listener state is STATE_ALIVE and
                 * for the particular context
                 */
                final AbstractListener abstractListener = (AbstractListener) notifyPlayerContextEventList
                        .elementAt(i);
                if ((abstractListener.getState() == AbstractListener.STATE_ALIVE)
                        && (abstractListener.getListenerData() == contextID)) {

                    ((PlayerContextStatusListener) abstractListener
                            .getListener())
                            .receivePlayerContextUpdate(playerContextEvent);
                }
            }
            if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
                AbstractListenerUtil.synchronize(notifyPlayerContextEventList);
                if (notifyPlayerContextEventList.isEmpty()) {
                    natSetPlayerContextCallback(null);
                }
            }
            handlerState = AbstractListenerUtil.STATE_INACTIVE;
        }
    }

    private PlayerContextStatusHandler() {
        notifyPlayerContextEventList = new Vector(0, 5);
        handlerState = AbstractListenerUtil.STATE_INACTIVE;
    }

    protected static PlayerContextStatusHandler getInstance() {

        if (playerContextCallBack == null) {
            playerContextCallBack = new PlayerContextStatusHandler();
        }
        return playerContextCallBack;
    }

    public void addListener(final PlayerContextStatusListener listener,
            final int contextID) {
        AbstractListener abstractListener = null;

        if (notifyPlayerContextEventList.isEmpty()) {
            natSetPlayerContextCallback(this);
        }

        if (null == (AbstractListenerUtil.getAbstractListener(
                notifyPlayerContextEventList, listener))) {
            if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                    || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

                abstractListener = new AbstractListener(listener,
                        AbstractListener.STATE_TO_ADD, contextID);
                this.handlerState = AbstractListenerUtil.STATE_DIRTY;
            } else {
                abstractListener = new AbstractListener(listener,
                        AbstractListener.STATE_ALIVE, contextID);
            }
            notifyPlayerContextEventList.addElement(abstractListener);
        }
    }

    public void removeListener(final PlayerContextStatusListener listener) {

        if (!notifyPlayerContextEventList.isEmpty()) {

            final AbstractListener abstractListener = AbstractListenerUtil
                    .getAbstractListener(notifyPlayerContextEventList, listener);
            if (abstractListener != null) {
                if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                        || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

                    abstractListener.setState(AbstractListener.STATE_TO_REMOVE);
                    this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                } else {
                    notifyPlayerContextEventList
                            .removeElement(abstractListener);
                }
            }

            if (notifyPlayerContextEventList.isEmpty()) {
                natSetPlayerContextCallback(null);
            }
        }
    }

    private native void natSetPlayerContextCallback(
            PlayerContextStatusHandler playerContextStatusHandler);

}