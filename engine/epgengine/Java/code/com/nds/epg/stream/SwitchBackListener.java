//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Switch Back                                          *
 *  Task/Module Name    :  com.nds.epg.stream                                   *
 *  File Name           :  SwitchBackListener.java                              *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.epg.stream;

import com.nds.epg.stream.SwitchBackDataEvent;

/**
 * <code>SwitchBackListener</code> interface is used to notify the Application
 * that switch over event is lapsed/expired.
 * 
 * <p>
 * Once Application tunes to service with tune parameter as
 * <code>SwitchBackAttribute</code> in <code>AddOnRequest</code> object. Middle ware initiates
 * timer for duration of alternate event. On time out, Middle ware notify as
 * Switch back notification.
 * </p>
 * 
 * On below action, Switch back timer will be stopped and switch back will not
 * happen <br>
 * <b>*</b> Tune away from the alternate channel <br>
 * <b>*</b> Any play back is started<br>
 * <b>*</b> Interactive app is launched <br>
 * <b>*</b> Standby <br>
 * </p>
 * 
 * @see StreamManager#tune(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)
 * @see StreamManager#addSwitchBackListener(SwitchBackListener listener)
 * @see StreamManager#removeSwitchBackListener(SwitchBackListener listener)
 */

public interface SwitchBackListener{
	/**
	 * Notification to Application that an Switch Over event is lapsed.
	 * 
	 * @param SwitchBackDataEvent
	 *            <code>SwitchBackDataEvent</code> object that the provide info about
	 *            switch back .
	 *             
	 */
	public void notifySwitchBack(SwitchBackDataEvent switchBackDataEvent);
}
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//