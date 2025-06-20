/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Engine                                               *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  EventStorageLocation.java                            *
 *  Author              :  Guruprasad Jois                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to return the storage location of the      *
 *                         recorded event                                       *
 *                      :                                                       *
 *                                                                              *
 *******************************************************************************/

package com.nds.epg.xtvsi;

/**
 * Interface provides the storage location of the recorded event.
 * This interface is not telling about the actual location in case of multiple
 * external disks.
 */
public interface EventStorageLocation {

    /**
     * The event is stored on the internal disk.
     */
    public static final int INTERNAL_DISK = 1;

    /**
     * The event is stored on the external disk.
     */
    public static final int EXTERNAL_DISK = 2;

}

