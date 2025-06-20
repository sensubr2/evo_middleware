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
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  com.nds.core.iXTV
*  File Name           :  IXTVEventStatusListener.java
*  Author              :  Praveen Kaliaperumal
*  Originated          :  
*
******************************************************************************/
package com.nds.core.iXTV;
//[FEATURE_IXTV_START]//

/**
 * Listener interface for handling iXTV event status
 */
public interface IXTVEventStatusListener {
	/**
	 * Invoked when an Event is booked/canceled/updated.
	 * 
	 * @param event
	 *            Response event object {@link IXTVEventStatusEvent}.
	 * 
	 */
	public void notifyXTVEventStatus(IXTVEventStatusEvent event);
}
//[FEATURE_IXTV_END]//

