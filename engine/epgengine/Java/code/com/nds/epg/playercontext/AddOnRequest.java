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
 *  Task/Module Name    :  com.nds.epg.playercontext                               *
 *  File Name           :  AddOnRequest.java                                    *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.epg.playercontext;

import com.nds.core.FeatureNotSupportedException;

/**
 * <code>AddOnRequest</code> class provides application with flexibility of
 * setting the additional attributes for tune in which they are interested in.
 * 
 * @see PlayerContext#select(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)
 */
public class AddOnRequest {

	/**
	 * Constant to indicate the tune to switch over Service.
	 * 
	 * <p>
	 * Once Application tunes to Switch over service by setting attributes as
	 * <code>SwitchBackAttribute </code> in AddOnRequest object . Middle ware
	 * initiates timer for duration of switch over event if the EIT-PF info is
	 * available. Once Switch over timer expires, Middle ware notify through
	 * Switch back notification <code>SwitchBackListener </code>.
	 * </p>
	 * 
	 * @see SwitchBackDataEvent
	 */
	public static final int ATTRIBUTE_TYPE_SWITCH_BACK = 1;
	/*
	 * Member to hold value of value of switch back
	 */
	//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
	private SwitchBackAttribute switchBackAttribute;
	//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//

	/**
	 * Method to set the attributes parameters in AddOnRequest object.
	 * 
	 * @see PlayerContext#select(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)
	 * 
	 * @throws IllegalArgumentException
	 *             if either key or object is not valid.
	 *             
	 * @throws FeatureNotSupportedException
	 *          if the feature is not enable
	 */

	public void setAttributes(final int key,final Object obj)
			throws IllegalArgumentException {
		if (obj == null) {
			throw new IllegalArgumentException();
		}
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
		if (FeatureNotSupportedException.featureEnabled){
		if ((key == ATTRIBUTE_TYPE_SWITCH_BACK)
				&& (obj instanceof SwitchBackAttribute)) {
			switchBackAttribute = (SwitchBackAttribute) obj;
		} else {
			throw new IllegalArgumentException();
		}
		}else
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
		{
			new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE);
		}
	}

	/**
	 * Method to get attributes parameter.
	 * <p>
	 * if the application has not set proper attributes for key, this method
	 * will return null
	 * </p>
	 * 
	 * @return object
	 * 
	 * @throws IllegalArgumentException
	 *             if key is not valid.
	 */
	public Object getAttributes(final int key) {
		Object obj = null;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (key == ATTRIBUTE_TYPE_SWITCH_BACK) {
                obj = this.switchBackAttribute;
			}
			else
			{
                throw new IllegalArgumentException();
			}
		} else
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
		{
			new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE);
		}
		return obj;
	}
}
