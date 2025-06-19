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
 *  File Name           :  AddOnRequest.java                                    *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.epg.stream;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;

/**
 * <code>AddOnRequest</code> class provides application with flexibility of
 * setting the additional attributes for tune in which they are interested in.
 *
 * @see StreamManager#tune(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)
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

	/**
	 * Constant to indicate that the tune is for Service list aquisition through
	 * DSMCC.
	 * <p>
	 * Application tunes to the Custom Service by setting
	 * {@link #ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION} Attribute and
	 * <code>SatelliteDeliveryDescriptor</code> object, then Middleware
	 * registers Other Network NIT with Core with the delivery descriptors
	 * provided by EPG and then Middleware tunes to the Custom Service and
	 * acquire the service list.
	 * </p>
	 */
	public static final int ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION = 2;

	/*
	 * Member to hold value of value of switch back
	 */
	//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
	private SwitchBackAttribute switchBackAttribute;
	//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//

	/*
	 * Object that holds the Delivery Descriptor.
	 */
	//[FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION_START]//
	private DeliveryDescriptor delivDesc = null;
	//[FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION_END]//


	/**
	 * This field will hold the key of the Add On Request attributes.
	 */
	private int attributeType = 0;

	/**
	 * Method to set the attributes parameters in AddOnRequest object.
	 *
	 * @param key
	 *            , Object </br> key - Key can be one of the attribute types.
	 *            {@link #ATTRIBUTE_TYPE_SWITCH_BACK} or
	 *            {@link #ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION}. Object -
	 *            Object should be an instance of SwitchBackAttribute if "key"
	 *            is {@link #ATTRIBUTE_TYPE_SWITCH_BACK}or if key is
	 *            {@link #ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION},object should
	 *            be an instance of SatelliteDeliveryDescriptor only as of now.
	 *            NOTE: We are only supporting for Satellite Descriptor as of
	 *            now.
	 *
	 * @see StreamManager#tune(Locator srcLocator, TuneParams tuneParams,
	 *      AddOnReques addOnRequest).
	 *
	 * @throws IllegalArgumentException
	 *             if either key or object is not valid. If key is
	 *             {@link #ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION}, and object
	 *             is not an instance of SatelliteDeliveryDescriptor, this
	 *             exception will be thrown.
	 *
	 * @throws FeatureNotSupportedException
	 *             if the feature is not enable
	 */

	public void setAttributes(final int key, final Object obj)
			throws IllegalArgumentException {
		if (obj == null
				|| ((key < ATTRIBUTE_TYPE_SWITCH_BACK) || (key > ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION))) {
			throw new IllegalArgumentException();
		}
		if (key == ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION) {
			//[FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION_START]//
			if (FeatureNotSupportedException.featureEnabled) {

				this.attributeType = key;
				if (obj instanceof SatelliteDeliveryDescriptor) {
					delivDesc = (SatelliteDeliveryDescriptor) obj;
				} else {
					throw new IllegalArgumentException();
				}

			} else
			//[FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION_END]//
			{
				new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION);
			}
		} else if (key == ATTRIBUTE_TYPE_SWITCH_BACK) {
			//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
			if (FeatureNotSupportedException.featureEnabled) {
				if (obj instanceof SwitchBackAttribute) {
					this.attributeType = key;
					switchBackAttribute = (SwitchBackAttribute) obj;
				} else {
					throw new IllegalArgumentException();
				}
			} else
			//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
			{
				new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE);
			}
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
		if (key == ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION) {
			//[FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION_START]//
			if (FeatureNotSupportedException.featureEnabled) {
				obj = this.delivDesc;
			} else
			//[FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION_END]//
			{
				new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION);
			}
		} else if (key == ATTRIBUTE_TYPE_SWITCH_BACK) {
			//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
			if (FeatureNotSupportedException.featureEnabled) {
				if (key == ATTRIBUTE_TYPE_SWITCH_BACK) {
					obj = this.switchBackAttribute;
				}
			} else
			//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
			{
				new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE);
			}
		} else {
			throw new IllegalArgumentException();
		}
		return obj;
	}
}

