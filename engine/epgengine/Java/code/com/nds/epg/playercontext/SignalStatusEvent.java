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
 *  File Name           :  SignalStatusEvent.java                               *
 *  Author              :  Tuttu Sunny                                          *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with signal status                 *
 *                      :                                                       *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * SignalStatusEvent provides an interface to the application to receive
 * notifications on the Signal status. The signal loss/lock needs to be notified to the
 * application based on the context
 */
public interface SignalStatusEvent extends PlayerContextEvent {

    /**
     * Returns the signal status for which the event notification was sent
     * 
     * @return signal status one of the values defined in
     *         {@link com.nds.epg.system.transportstream TunerStatus}
     * @see com.nds.epg.system.transportstream TunerStatus
     * 
     */
    public int getStatus();

}
