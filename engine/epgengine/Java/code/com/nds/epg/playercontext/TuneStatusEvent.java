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
 *  File Name           :  TuneStatusEvent.java                                 *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with tune state                    *
 *                      :                                                       *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * PlayerTuneStatusEvent provides an interface to the application to receive
 * notifications on the tune request status. The tune call made by the
 * application can be an asynchronous request where by the application needs to
 * be notified of the result based on the context.
 * 
 */
public interface TuneStatusEvent extends PlayerContextEvent {

    /**
     * Indicates that the Tune request is successfully initiated.
     */
    public static final byte TUNE_INITIATED = 1;

    /**
     * Indicates that the Tune request to the MiddleWare is pending.
     */
    public static final byte TUNE_PENDING = 2;

    /**
     * Indicates that Tuning is skipped in fast channel change mode.
     */
    public static final byte TUNE_SKIPPED = 3;

    /**
     * Indicates that Tuning is not supported on the given service.
     */
    public static final byte TUNE_NOT_SUPPORTED = 4;

    /**
     * Indicates that TS not found to tune.
     */
    public static final byte TUNE_TS_NOT_FOUND = 5;

    /**
     * Returns the tune status for which the event notification was sent
     * 
     * @return tuner status one of the values defined in
     *         {@link com.nds.epg.playercontext.TuneStatusEvent TuneStatusEvent}
     * @see com.nds.epg.playercontext.TuneStatusEvent TuneStatusEvent
     * 
     */
    public int getStatus();

}
