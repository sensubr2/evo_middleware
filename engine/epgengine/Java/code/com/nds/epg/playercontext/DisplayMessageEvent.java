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
 *  File Name           :  DisplayMessageEvent.java                             *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with display message               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * DisplayMessageEvent provides an interface to the application to retrieve the
 * on screen display message related to the event. This notification is linked
 * to the context for which the notification was received via
 * {@link com.nds.epg.playercontext.PlayerContextEvent PlayerContextEvent}.
 * 
 */
public interface DisplayMessageEvent extends CADRMStatusEvent {

}
