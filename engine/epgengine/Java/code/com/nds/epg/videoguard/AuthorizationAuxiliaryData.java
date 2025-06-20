//[FEATURE_ENABLE_HEP_SUPPORT_START]//

/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************
 *                                                                             *
 *  Project Name        :  VMEngine                                            *
 *  Task/Module Name    :  com.nds.epg.videoguard                              *
 *  File Name           :  AuthorizationAuxiliaryData.java                          *
 *  Author              :  Karuppaiya.K		                               *
 *  Originated          :                                                      *
 *                                                                             *
 *  Description         :                                                      *
 *                      :                                                      *
 *                                                                             *
 *******************************************************************************
 *                                                                             *
 *  Last Modification  (Ref. PVCS for Modification History)                    *
 *  -------------------------------------------------------                    *
 *                                                                             *
 *******************************************************************************/

package com.nds.epg.videoguard;

/**
 * The Interface AuthorizationAuxiliaryData used by Application for Head End
 * Purchase. Application has to set one or more offer id or asset id or fecm,
 * based on the property type available in the project. This interface suppose
 * to be used only for the HE purchase case where verifier not involved.
 */
public final class AuthorizationAuxiliaryData {

	/**
	 * if the project (HEP server) supports offer id based mechanism, Then
	 * application uses this constant to indicate that
	 * {@link AuthorizationAuxiliaryData} object should be processed to retrieve
	 * offer id(s).
	 */
	public static final int CONTENT_PROPERTY_TYPE_OFFER_ID = 0x01;

	/**
	 * Application uses this constant to indicate that
	 * {@link AuthorizationAuxiliaryData} object should be processed to retrieve
	 * asset id(s).
	 */
	public static final int CONTENT_PROPERTY_TYPE_ASSET_ID = 0x02;

	/**
	 * if the application/project (HEP server) unable to fetch offer id list for
	 * a particular asset. Then application uses this constant to indicate that
	 * {@link AuthorizationAuxiliaryData} object should be processed to retrieve
	 * FECM(s). Implementation may not be there for this case, as of now. Shall
	 * be taken up later.
	 */

	public static final int CONTENT_PROPERTY_TYPE_HFECM = 0x04;

	/*
	 * This Constant is used by application to differentiate actual values from
	 * object initialization values.
	 */
	private static final int CONTENT_PROPERTY_TYPE_INVALID = 0x00;

	private long[] offerIDs;
	private long[] assetIDs;
	private long deviceIdInfo;
	private int exclusionCriteriaMask = CONTENT_PROPERTY_TYPE_INVALID;

	protected AuthorizationAuxiliaryData() {
		assetIDs = null;
		offerIDs = null;
		deviceIdInfo = 0;
	}

	/**
	 * Sets the property type and auxiliary data like offer id/asset id/fecm for
	 * an on demand or broadcast content.
	 * 
	 * @param propertyType
	 *            propertyType value should be one of
	 *            {@link AuthorizationAuxiliaryData#CONTENT_PROPERTY_TYPE_OFFER_ID}
	 *            or
	 *            {@link AuthorizationAuxiliaryData#CONTENT_PROPERTY_TYPE_ASSET_ID}
	 *            or
	 *            {@link AuthorizationAuxiliaryData#CONTENT_PROPERTY_TYPE_HFECM}
	 *
	 * @param deviceId
	 *            id of the device requesting for the authorization. As of now
	 *            it is of type long.
	 * 
	 * @param value
	 *            array of object of type int to set offer id or asset id. 
	 * 
	 * @throws IllegalArgumentException
	 *             throws illegal argument exception if propertyType is invalid.
	 *             throws illegal argument exception if value is null. throws
	 *             illegal argument exception if device_id is null.
	 */
	public AuthorizationAuxiliaryData(final int propertyType,
			final Object[] propertyValue, final Object deviceId) {

		if( (deviceId != null) && (deviceId instanceof Long) 
			&& (exclusionCriteriaMask == CONTENT_PROPERTY_TYPE_INVALID)) {
			deviceIdInfo = ((Long)deviceId).longValue();
		} else {
			throw new IllegalArgumentException();
		}
		
		switch (propertyType) {

		case CONTENT_PROPERTY_TYPE_OFFER_ID:
			if ((propertyValue != null) && (propertyValue instanceof Long[])) {
				if (propertyValue.length > 0) {
					offerIDs = new long[propertyValue.length];
					exclusionCriteriaMask = CONTENT_PROPERTY_TYPE_OFFER_ID;	
					for (int i = 0; i < propertyValue.length; i++) {
						offerIDs[i] = ((Long) propertyValue[i]).longValue();
					}
				} else {
					throw new IllegalArgumentException();
				}
			} else {
				throw new IllegalArgumentException();
			}

			break;
		case CONTENT_PROPERTY_TYPE_ASSET_ID:
			if ((propertyValue != null) && (propertyValue instanceof Long[])) {
				if (propertyValue.length > 0) {
					assetIDs = new long[propertyValue.length];
					exclusionCriteriaMask = CONTENT_PROPERTY_TYPE_ASSET_ID;						
					for (int i = 0; i < propertyValue.length; i++) {
						assetIDs[i] = ((Long) propertyValue[i]).longValue();
					}
				} else {
					throw new IllegalArgumentException();
				}
			} else {
				throw new IllegalArgumentException();
			}

			break;
		/**
		 * The handling for one or more hFECM case shall be taken later either
		 * by declaring String[] or by introducing new class for FECM, without
		 * changing the prototype.
		 */
		case CONTENT_PROPERTY_TYPE_HFECM:
		case CONTENT_PROPERTY_TYPE_INVALID:
		default:
			throw new IllegalArgumentException();

		}

	}

	/**
	 * Gets the offer id or asset id or fecm list set for an on demand or
	 * broadcast content.
	 * 
	 * @param propertyType
	 *            propertyType value should be one of
	 *            {@link AuthorizationAuxiliaryData#CONTENT_PROPERTY_TYPE_OFFER_ID}
	 *            or
	 *            {@link AuthorizationAuxiliaryData#CONTENT_PROPERTY_TYPE_ASSET_ID}
	 *            or
	 *            {@link AuthorizationAuxiliaryData#CONTENT_PROPERTY_TYPE_HFECM}
	 * 
	 * @return array of object of type Object. The return Object may be the
	 *         instance of Long[] or String[] & etc., based on the propertyType
	 *         param.
	 * @throws IllegalArgumentException
	 *             throws illegal argument exception if propertyType is invalid.
	 * 
	 */
	public Object[] getAuthorizationAuxiliaryData(final int propertyType) {

		Object[] propertyValue = null;
		long[] property = null;

		switch (propertyType & exclusionCriteriaMask) {
		
		case CONTENT_PROPERTY_TYPE_OFFER_ID:
			property = offerIDs;
		break;
		
		case CONTENT_PROPERTY_TYPE_ASSET_ID:
			property = assetIDs;
		break;

		case CONTENT_PROPERTY_TYPE_HFECM:
		case CONTENT_PROPERTY_TYPE_INVALID:
		default:
			throw new IllegalArgumentException();
		}
		
		propertyValue = new Long[property.length];

		for (int i = 0; i < property.length; i++) {
			propertyValue[i] = new Long(property[i]);
		}

		return propertyValue;

	}

}

//[FEATURE_ENABLE_HEP_SUPPORT_END]//
