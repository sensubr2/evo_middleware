/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Implementation
 *  Task/Module Name    :  com.nds.epg.stream
 *  File Name           :  TransitionEventListener.Java
 *  Author              :  Kishan Malur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system;

import java.net.URL;

/**
 * Define the interface by which clients are notified of entering 
 * or leaving pending load ITV notifications.
 */
public interface AppTransitionListener {
	/**
	 * Notification that an ITV application is present for the current service.
	 * 
	 * @param URL
	 *            the start URL Of the ITV application which is attached tuned Service.
	 * 
	 */
	public void notifyAppURL(URL url);

}
