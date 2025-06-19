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
 *  File Name           :  ContextSwapStatusListener.java                       *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Listener which deals with status of swap call        *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * ContextSwapUpdateListener provides an interface to the application to listen
 * to the status of the context swap request.
 * <p>
 * Application can request for a context swap using
 * {@link PlayerContextManager#swapContext(PlayerContext, PlayerContext, ContextSwapStatusListener)}.
 */
public interface ContextSwapStatusListener {

    /**
     * Swap operation succeeded
     */
    public static final int SWAP_STATUS_SUCCESS = 0;

    /**
     * Swap operation failed
     */
    public static final int SWAP_STATUS_FAILURE = 1;

    /**
     * Notification on status of the swap operation
     * 
     * @param swapStatus
     *            SWAP_STATUS_SUCCESS or SWAP_STATUS_FAILURE based on the result
     *            of the swap operation
     */
    public void notifySwapStatus(int swapStatus);

}
