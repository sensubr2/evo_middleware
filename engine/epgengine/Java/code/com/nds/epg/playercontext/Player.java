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
 *  File Name           :  Player.java                                          *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with player                        *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * <code>Player</code> provides an interface to the application to perform
 * operations on the currently playing content.
 * <p>
 * The player context is currently limited only to live viewing. However, the
 * playback of recorded content and decoding of audio content is intended to be
 * supported in future.
 * <p>
 * 
 */
public interface Player {

    /**
     * Returns the context that is associated with this player
     * 
     * @return Main context or PIP context
     * @throws PlayerContextException
     *             If unable to get the player context
     */
    public PlayerContext getPlayerContext() throws PlayerContextException;

}
