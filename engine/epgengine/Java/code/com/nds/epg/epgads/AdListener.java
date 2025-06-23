/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  com.nds.epg.epgads
*  File Name           :  AdListener.java
*  Author              :  Rajendra R
*  Originated          :
*  Description         :  Interface to notify Ads
*
******************************************************************************/

package com.nds.epg.epgads;

/**
 * <p>
 * AdListener
 * Application implements this Interface to get notified to display Ad.
 * </p>
 */

public interface AdListener {
	/**
	 * Method to notify the current Ad asset to display.
	 *
	 * @param AdAsset is the interface to get the details of the current Ad Asset.
	 *
	 */
	public void notifyAd(AdAsset adAsset);
}

