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
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  PlayerContextStatusListener.java                     *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Listener to deal with all kinds of player context    * 
 *                          notifications                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * <code>PlayerContextStatusListener</code> provides a single interface to the
 * application for all player context related notifications. These include
 * notifications of service status, tuning status, component running status, CA
 * status, stream state, and review buffer state.
 * 
 * The application can register this single listener and be notified of all
 * status updates related to player context through the
 * {@link com.nds.epg.playercontext.PlayerContextEvent PlayerContextEvent}.
 * 
 */
public interface PlayerContextStatusListener {

    /**
     * Notification when there is a change in the player context status. The
     * player context event contains the information on the type of notification
     * and the event for which the notification is sent. Application needs to
     * interpret the notification based on the type that is mentioned in the
     * PlayerContextEvent and determine if the notification was sent for service
     * status, tuning status, CA status, component running status, stream state
     * or review buffer state.
     * 
     * @param playerContextEvent
     *            Type of the player context event.
     * @see com.nds.epg.playercontext.PlayerContextEvent PlayerContextEvent
     * @see com.nds.epg.playercontext.BlockedChannelStatusEvent
     * @see com.nds.epg.playercontext.CAStatusEvent
     * @see com.nds.epg.playercontext.DisplayMessageEvent
     * @see com.nds.epg.playercontext.StreamStateEvent
     * @see com.nds.epg.playercontext.TuneStateEvent
     * @see com.nds.epg.playercontext.UnknownCASEvent
     * @see com.nds.epg.playercontext.ViewingStatusEvent
     * 
     */
    public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent);
}
