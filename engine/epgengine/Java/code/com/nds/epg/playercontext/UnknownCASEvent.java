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
 *  File Name           :  UnknownCASEvent.java                                 *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with UnknownCASEvent               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * UnknownCASEvent provides an interface to the application for getting the
 * unknown CAS ID for the corresponding CA status that is notified to the
 * application.
 */
public interface UnknownCASEvent extends CADRMStatusEvent {

    /**
     * Method can be used to query all the unknown CA system ID if application
     * gets CA message indicating Unknown CA system ID. This is posted if the
     * elementary stream is scrambled with some other (other then current CA
     * System IDs) CA System.
     * 
     * @return Integer array that represent the unknown CA system id's. Size of
     *         array denotes number of unknown CA system ID.
     * @throws VideoGuardException
     *             : If number of available unknown CA system id is 0.
     */
    public abstract int[] getUnknownCASystemId() throws PlayerContextException;

}
