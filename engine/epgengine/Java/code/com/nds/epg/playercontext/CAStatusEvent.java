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
 *  File Name           :  CAStatusEvent.java                                   *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with CAStatusEvent                 *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

import com.nds.epg.videoguard.CAMessage;

/**
 * The <code>CAStatusEvent</code> provides information on the current status of
 * the set top box, related to conditional access, based on the context.
 * 
 * <p>
 * At any given time there could be different CA conditions prevailing for the
 * current watched event or for a future event. There could be viewing problems
 * and purchase problems. The state of conditional access for a given service or
 * program is known as CA Status. A change in the CA status is notified through
 * <code>CAStatusEvent</code> interface.
 * </p>
 * <p>
 * A service has primary and secondary components based on service type. For a
 * digital TV service, audio and video would be the primary components and data
 * component would be classified as secondary. For a pure interactive service
 * the data component would be the primary component. The CAStatus could be
 * different for the primary and secondary components and system behavior would
 * need to vary accordingly. This interface provides CA status information for
 * primary as well as secondary components.
 * </p>
 * <p>
 * If multiple CA problems exist at the same time the underlying middleware
 * prioritizes and sends only the highest priority problem notification.
 * 
 * @see com.nds.epg.videoguard.CAProblem </p>
 */
public interface CAStatusEvent extends PlayerContextEvent {

    /**
     * Method will return the current CA Message from CA Status related to the
     * context on which the event is being viewed. The message returned is that
     * corresponding to the highest priority CAProblem.
     * 
     * @return The current CA Message from CA Status.
     * @see com.nds.epg.videoguard.CAMessage
     */
    public CAMessage getCAMessage();

}
