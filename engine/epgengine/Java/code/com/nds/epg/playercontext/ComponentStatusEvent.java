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
 *  File Name           :  ComponentStatusEvent.java                            *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with component status              *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

/**
 * ComponentStatusEvent provides an interface for handling changes in the
 * running status of components on the current decoding event.
 * 
 * It is invoked when the running status of a component on the current service
 * changes.
 */
public interface ComponentStatusEvent extends PlayerContextEvent {

    /**
     * Video component type
     */
    public static final int COMPONENT_TYPE_VIDEO = 0x01 ;

    /**
     * Audio component type
     */
    public static final int COMPONENT_TYPE_AUDIO = 0x02 ;

    /**
     * Data component type
     */
    public static final int COMPONENT_TYPE_DATA = 0x04 ;

    /**
     * Subtitles component type
     */
    public static final int COMPONENT_TYPE_SUBTITLES = 0x08 ;

    /**
     * Teletext component type
     */
    public static final int COMPONENT_TYPE_TELETEXT = 0x10 ;

    /**
     * DSMCC component type
     */
    public static final int COMPONENT_TYPE_DSMCC = 0x20 ;

    /**
     * Error running status. Service/component not found or unavailable.
     */
    public static final int RUNNING_STATUS_ERROR = 0 ;

    /**
     * Waiting running status. Service/component exists but is unable to run at
     * this time.
     */
    public static final int RUNNING_STATUS_WAITING = 2 ;

    /**
     * Timeout status. Service/component not found or unavailable.
     */
    public static final int RUNNING_STATUS_TIMEOUT = 3;

    /**
     * Running status OK which means that the component is available and
     * running.
     */
    public static final int RUNNING_STATUS_OK = 4 ;

    /**
     * Gets the type of component whose running status has changed. (video,
     * audio, DSMCC, data, subtitles or tele text).
     * 
     * @return componentType. <br>
     *         one of the following values COMPONENT_TYPE_VIDEO,
     *         COMPONENT_TYPE_AUDIO, COMPONENT_TYPE_DATA, COMPONENT_TYPE_DSMCC,
     *         COMPONENT_TYPE_TELETEXT or COMPONENT_TYPE_SUBTITLES,
     */

    public int getComponentType();

    /**
     * Gets the components running status for the corresponding component type
     * 
     * @return componentStatus <br>
     *         One of the following values RUNNING_STATUS_OK,
     *         RUNNING_STATUS_ERROR, RUNNING_STATUS_WAITING,
     *         RUNNING_STATUS_TIMEOUT
     */
    public int getComponentStatus();

}
