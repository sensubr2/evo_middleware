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
 *  File Name           :  SwitchBackDataEvent.java                             *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.epg.stream;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;

/**
 * <code>SwitchBackDataEvent</code> interface which provides Service information
 * for Switch back.This class object is only valid ,if Application has made tune
 * request with AddonRequest with switchBackAttribute.
 * 
 * <p>
 * Once Application tunes to switch over service with tune parameter as
 * <code>SwitchBackAttribute</code> in <code>AddOnRequest</code> object. Middle ware
 * initiates timer for duration of alternate event. On time out, Middle ware
 * notify as <code>SwitchBackDataEvent</code>.
 * </p>
 * 
 * Switch back timer will be stopped and switch back will not take place on
 * below action<br>
 * <b>*</b> Tune away from the alternate channel<br>
 * <b>*</b> Any play back is started<br>
 * <b>*</b> Interactive application is launched <br>
 * <b>*</b> Standby <br>
 * </p>
 * 
 * @see AddOnRequest#setAttributes()
 * @see AddOnRequest#getAttributes()
 * @see StreamManager#tune(Locator locator, TuneParams tuneParams, AddOnRequest
 *      addOnRequest)
 * @see SwitchBackListener#notifySwitchBack()
 */
public interface SwitchBackDataEvent {

	/**
	 * Method to get the alternate (Switch over) Service locator.
	 * 
	 * <p>
	 * Middle ware caches the alternate Service locator which is passed during
	 * tune call <br>
	 * This service locator Info is cleared only if STB tunes away from the
	 * alternate channel <br>
	 * </p>
	 * 
	 * @see SwitchBackAttribute#setServiceLocator
	 * @throws InvalidLocatorException
	 *             thrown if Locator Object is invalid.
	 * 
	 * @return Locator object <br>
	 * 
	 * */
	public Locator getSwitchOverServiceLocator() throws InvalidLocatorException;

	/**
	 * Method to get the original (switch back) Service locator.
	 * 
	 * <p>
	 * Middle ware caches the alternate Service locator which is passed during
	 * tune call <br>
	 * This service locator Info is cleared on below action <br>
	 * <b>*</b> Tuning away from the alternate channel <br>
	 * <b>*</b> Service got removed on Service update (BAT/Scanning)<br>
	 * </p>
	 * 
	 * @throws InvalidLocatorException
	 *             thrown if Locator Object is invalid.
	 * 
	 * @return Locator object <br>
	 * @see Locator
	 * */
	public Locator getServiceLocator() throws InvalidLocatorException;

}
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//