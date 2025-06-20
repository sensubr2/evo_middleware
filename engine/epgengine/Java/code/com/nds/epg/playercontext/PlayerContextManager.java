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
 *  File Name           :  PlayerContextManager.java                            *
 *  Author              :  Ramanan M                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to manage and control Player Contexts      *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

import com.nds.core.epg.playercontext.PlayerContextManagerImpl;

/**
 * <p>
 * PlayerContextManager is a singleton class that provides an application with
 * an interface to manage the Player Context. It provides methods to get the
 * available player context and methods to control the same. Application can
 * retrieve the contexts during boot-up time and should retain them for further
 * functionalities (like streaming) over the context. Main context should be
 * initialized with appropriate controls and listeners in boot-up time.
 * 
 * NOTE: The application will need to use the player context related interfaces
 * only for additional non-primary contexts (example PIP). For the primary
 * context, the application should continue to use the existing interfaces from
 * {@link com.nds.epg.stream StreamManager} and {@link com.nds.epg.stream
 * Stream}
 * </p>
 */
public abstract class PlayerContextManager {

    private static PlayerContextManager instance = null;

    protected PlayerContextManager() {
        super();
    }

    /**
     * This is used to retrieve the PlayerContextManager, which is a singleton
     * and used for player context related operations.
     * 
     * @return the instance of the PlayerContextManager. Note: subsequent calls
     *         to this method will return the same instance
     */
    public static PlayerContextManager getInstance() {

        if (instance == null) {
            instance = new PlayerContextManagerImpl();
        }
        return instance;
    }

    /**
     * This is used to retrieve the available list of PlayerContexts. All the
     * supported context objects will be returned to application with
     * default/current initialized values. Application should initialize the
     * controls and listeners for the retrieved main context in boot-up time
     * it-self
     * 
     * @return the array of the PlayerContext instances.
     * 
     * @throws PlayerContextException
     *             If unable to retrieve the contexts
     */
    public abstract PlayerContext[] getContext() throws PlayerContextException;

    /**
     * This is used to get the PlayerContext with the required context id
     * 
     * @param contextID
     *            the identifier which refers to one of the decoders
     * @return the PlayerContext.
     * 
     * @throws PlayerContextException
     *             If contextID is invalid
     */
    public abstract PlayerContext getContext(int contextID)
            throws PlayerContextException;

    /**
     * This method is used to swap the component running on one context on the
     * other context. The context view ports and properties of the contexts will
     * be swapped. The context1 will become the context2 vice versa. Application
     * should refresh the context view-port and listen to the
     * {@link com.nds.epg.playercontext.ContextSwapStatusListener
     * ContextSwapStatusListener} to know the status of the swap operation.
     * 
     * @param context1
     *            Player context1 which needs to be swapped.
     * @param context2
     *            Player context2 which needs to be swapped.
     * @param listener
     *            ContextSwapStatusListener to listen to the status of the swap
     *            operation
     * @throws IllegalArgumentException
     *             if invalid context or listener is passed.
     * @throws PlayerContextException
     *             If unable to swap the context or if same context is passed
     */
    public abstract void swapContext(PlayerContext context1,
            PlayerContext context2, ContextSwapStatusListener listener)
            throws PlayerContextException;
}
