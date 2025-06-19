//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  UserProfileProperty.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile property.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

import java.util.Hashtable;

/**
 * <code>UserProfileProperty</code> defines interfaces to set/get request
 * parameters corresponding to which response is expected.
 * 
 * @see UserProfilePropertyType
 * @see UserProfilePropertyFilterTypes
 */
public interface UserProfileProperty {
	/**
	 * Method to get the property type sets with the object.
	 * 
	 * @return {@link UserProfilePropertyType}.
	 */
	public int getType();

	/**
	 * Method to get the property value set in case of
	 * {@link UserProfileRequest#REQUEST_TYPE_SET} and the property value
	 * received in case of {@link UserProfileRequest#REQUEST_TYPE_GET}.or
	 * {@link UserProfileRequest#REQUEST_TYPE_GET_RECENT_DATA}
	 * 
	 * @return Object - NULL will be return if not set by
	 *         {@link #setValue(Object)}.<br> {@link String} in case of property
	 *         type is
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_HOUSE_HOLD_ID},<br>
	 *         {@link ServerInfo} in case of property type is
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_CMDC_SERVER_INFO} or
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_UPM_SERVER_INFO} or
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_PPS_SERVER_INFO},<br>
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_PRM_SERVER_INFO},<br>
	 *         {@link SubscriptionInfo} in case of property type is
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO}
	 *         ,<br> {@link String} in case of property type
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_VOD_CATALOG_ID}
	 *         {@link UserProfilePropertyType#PROPERTY_TYPE_CMDC_REGION_ID}
	 */
	public Object getValue();

	/**
	 * Method to set the property value
	 * 
	 * @param value
	 *            The value will be varied based on the property type.
	 *            {@link Integer} in case of propertyType is
	 *            {@link UserProfilePropertyType#PROPERTY_TYPE_USER_RATING}
	 *
	 * @throws IllegalArgumentException
	 *             the type passed other than Integer for the propertyType
	 *             {@link UserProfilePropertyType#PROPERTY_TYPE_USER_RATING}
	 */
	public void setValue(final Object value);

	/**
	 * Method to get the input data set with the object
	 * 
	 * @return Hashtable - NULL will be return if not set by
	 *         {@link #setInputData(Hashtable)}
	 */
	public Hashtable getInputData();

	/**
	 * Method to set the input data
	 * 
	 * <p>
	 * This hash table will be a set of
	 * <code><UserProfilePropertyFilterTypes, Object></code> where
	 * {@link UserProfilePropertyFilterTypes} provides the filter constants and
	 * {@link Object} provides the corresponding data.
	 * </p>
	 * 
	 * Note: Currently for the filtering based on LOCATOR, only the LOCATOR type
	 * {@link com.nds.epg.appbase.Locator#LOCATOR_TYPE_IP_EVENT}
	 * {@link com.nds.epg.appbase.Locator#LOCATOR_TYPE_GROUP_CONTENT} are supported.
	 * 
	 * @throws IllegalArgumentException
	 *             The input parameter is based on property type. Example, for
	 *             {@link UserProfilePropertyType#PROPERTY_TYPE_USER_RATING}
         *             {@link UserProfilePropertyType#PROPERTY_TYPE_USER_RATING_POST}
	 *             input parameter is other than
	 *             {@link UserProfilePropertyFilterTypes#LOCATOR},
	 *             {@link UserProfilePropertyFilterTypes#PANEL_ID},
	 *             {@link UserProfilePropertyFilterTypes#PROFILE_ID}<br>
	 *             {@link UserProfilePropertyFilterTypes#STAR_RATING_RANKING}<br>
	 *             {@link UserProfilePropertyFilterTypes#LIKE_OR_DISLIKE}<br>
	 *             If locator type passed other than
	 *             {@link com.nds.epg.appbase.Locator#LOCATOR_TYPE_IP_EVENT}
	 *             {@link com.nds.epg.appbase.Locator#LOCATOR_TYPE_GROUP_CONTENT}
	 */
	public void setInputData(final Hashtable reqData);
}
//[FEATURE_DUPM_SUPPORT_END]//
