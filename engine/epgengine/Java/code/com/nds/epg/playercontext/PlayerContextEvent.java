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
 *  File Name           :  PlayerContextEvent.java                              *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with events related                * 
 *                          to player context                                   *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * <code>PlayerContextEvent</code> provides the application with an interface to
 * receive the notifications associated with the status updates of the
 * PlayerContext.
 * <p>
 * The PlayerContextEvent abstracts different types of player context
 * notifications into a single Event. The type of the PlayerContextEvent
 * determines the type of notification. The notifications can arrive for service
 * status, tune status, CA status, component running status, stream state or
 * review buffer state.
 */
public interface PlayerContextEvent {

    /**
     * Gets the type of notification that the player context event contains. <br>
     * The application receives this notification when status regarding either
     * one of the following is to be notified: <br>
     * 1. Service status <br>
     * 2. Tuning status<br>
     * 3. Stream state change<br>
     * 4. Review buffer state change (For Future use) <br>
     * 5. Component running status <br>
     * 6. One of the several CA status:<br>
     * a. Unknown CAS<br>
     * b. Event Blocked status<br>
     * c. Purchase status<br>
     * d. Viewing status<br>
     * e. Display message
     * 
     * @return notification type. <br>
     *         {@link com.nds.epg.playercontext.PlayerContextEventType
     *         PlayerContextEventType}
     */
    public int getType();

    /**
     * Gets the context of the player for which the notification has arrived.
     * 
     * @return PlayerContext object
     * @see com.nds.epg.playercontext.PlayerContext PlayerContext
     * @throws PlayerContextException
     *             If unable to get the player context
     */
    public PlayerContext getPlayerContext() throws PlayerContextException;

}
