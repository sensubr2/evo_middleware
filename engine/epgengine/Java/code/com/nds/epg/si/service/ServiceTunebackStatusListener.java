/*****************************************************************************
*  Copyright (c) 2024  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : VMEngine
*  Task/Module Name   : com.nds.epg.si.service
*  File Name          : ServiceTunebackStatusListener.java
*  Author             : Veeravenkata ram prasad y
*  Originated         :
*  Description        : Define the interface by which clients are notified of 
*  						service tune back status
*
********************************************************************************/
//[FEATURE_CHANNEL_SEGMENTATION_START]//
/**
 * Define the interface by which clients are notified of service tune back
 * status notifications
 */
package com.nds.epg.si.service;


import com.nds.epg.si.service.ServiceLocator;

public interface ServiceTunebackStatusListener {

    /**
     * This is the callback method by which EPG will get notified for
     * handling the Tune call back confirmation. After getting the callback
     * Application should tune back to the last tuned service.
     *
     * @param serviceLocator
     *            Service (Enhanced segmented service) to tune back.
     */
    public void notifyServiceTunebackStatus(ServiceLocator serviceLocator);
}
//[FEATURE_CHANNEL_SEGMENTATION_END]//

