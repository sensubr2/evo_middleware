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
*  File Name          : SwitchedServiceInfo.java
*  Author             : Veeravenkata ram prasad y
*  Originated         :
*  Description        : SwitchedServiceInfo class
*
********************************************************************************/
//[FEATURE_CHANNEL_SEGMENTATION_START]//
package com.nds.epg.si.service;

import com.nds.epg.si.service.ServiceLocator;

  /**
   * Define the interface by which clients get the Switched Service information
   * like switched service locator, original service locator, switched service
   * audio language, switched service solt end time
   */
public interface SwitchedServiceInfo {

	/**
	 * Method to get the switched service locator
	 *
	 * @return int:Returns the switched service locator
	 *
	 * @return Locator object <br>
	 */
	public ServiceLocator getServiceLocator();
	/**
	 * Method returns the audio language string to apply on switched/target Service
	 *
	 * @return the audioLang i.e. {@link ISO639Lang}
	 */
	public String getAudioLang();
}
//[FEATURE_CHANNEL_SEGMENTATION_END]//

