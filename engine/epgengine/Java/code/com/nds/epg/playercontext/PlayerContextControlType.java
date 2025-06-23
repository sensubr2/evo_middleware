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
 *  File Name           :  PlayerContextControlType.java                        *
 *  Author              :  Ramanan M                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface with different control types used          *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * PlayerContextControlType provides an interface to get the type of the player
 * context control. Note : Currently only the video control type is supported
 * for contexts.
 */
public interface PlayerContextControlType {
    /**
     * player context video control type
     */
    public static final byte VIDEO = 0;
}
