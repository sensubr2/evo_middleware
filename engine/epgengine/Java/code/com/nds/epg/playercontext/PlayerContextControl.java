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
 *  File Name           :  PlayerContextControl.java                            *
 *  Author              :  Ramanan M                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to control various aspects of context      *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * The <code>PlayerContextControl</code> provides an interface to control
 * various aspects of the Player context like video and audio options. NOTE:
 * Currently only video options controls are introduced
 * 
 */
public interface PlayerContextControl {

    /**
     * Gets the type of the player control.
     * 
     * @return control type <br>
     *         one of the values defined in
     *         {@link com.nds.epg.playercontext.PlayerContextControlType
     *         PlayerContextControlType}
     */

    public int getType();

}
