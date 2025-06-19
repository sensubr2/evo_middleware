//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  SearchFailureResponse.java
 *  Author              :  Loganathan Ramdass
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * The <code>SearchFailureResponse</code> provides an interface to get the
 * global search failure response.
 */
 
public interface SearchFailureResponse {

	/** ******************** Error Source ************************* */

	/**
	* Constant to indicate the undefined error source id.
	*/
	public static final int ERROR_SOURCE_UNDEF = -1;

	/**
	 * Constant to indicate the source of error is cmdc.
	 */
	public static final int ERROR_SOURCE_CMDC = 0;

	/**
	 * Constant to indicate the source of error is two way catalogue(TWC).
	 */
	public static final int ERROR_SOURCE_TWC = 1;

	/**
	 * Constant to indicate the source of error is promotion engine.
	 */
	public static final int ERROR_SOURCE_PROMOTION_ENGINE = 2;

	/**
	 * Constant to indicate the source of error is recommendation engine.
	 */
	public static final int ERROR_SOURCE_RECOMMENDATION_ENGINE = 3;

	/**
	 * Constant to indicate the source of error is traxis web.
	 */
	public static final int ERROR_SOURCE_TRAXIS_WEB = 4;

	/**
	 * Constant to indicate the source of error is HEP.
	 */
	public static final int ERROR_SOURCE_HEP = 5;

	/**
	 * Constant to indicate the source of error is UPM.
	 */
	public static final int ERROR_SOURCE_UPM = 6;

	/** ******************** Error Id ************************* */
	/**
	* Constant to indicate the undefined error id.
	*/
	public static final int ERROR_ID_UNDEF = -1;

	/**
	 * Constant to indicate the general error i.e. internal error to the head
	 * end or like Head end is not able to recognize the STB identity etc.
	 */
	public static final int ERROR_ID_GENERAL = 0;

	/**
	 * Constant to indicate the error is because of bad request. Bad request
	 * could be something like wrong content identifier, language code is not of
	 * 3 characters etc.
	 */
	public static final int ERROR_ID_BAD_REQUEST = 1;

	/**
	 * Constant to indicate the head end is able to establish communication with
	 * other head end components like TRAXIS_WEB, TWC etc.
	 */
	public static final int ERROR_ID_DATA_COMMS_ERROR = 2;

	/**
	 * Constant to indicate the data is not available for the requested content.
	 */
	public static final int ERROR_ID_DATA_UNAVAILABLE = 3;

	/**
	 * Constant to indicate that the request failed to be executed on the
	 * Promotion Engine.
	 */
	public static final int ERROR_ID_REDEEM_COUPON_GENERAL_ERROR = 4;

	/**
	 * Constant to indicate that the request failed due to offer price has expired.
	 */
	public static final int ERROR_ID_OFFER_EXPIRED = 5;

	/**
	 * Constant to indicate that the request failed due to offer already reserved
	 */
	public static final int ERROR_ID_OFFER_ALREADY_RESERVED = 6;

	/**
	 * Constant to indicate that the request failed due to offer already entitled
	 */
	public static final int ERROR_ID_OFFER_ALREADY_ENTITLED = 7;

	/**
	 * Constant to indicate that the request failed due to Server too busy
	 */
	public static final int ERROR_ID_CMDC_SERVER_BUSY = 8;

	/**
	 * Constant to indicate that the domain is not authorized, mainly house hold ID related errors
	 */
	public static final int ERROR_ID_DOMAIN_NOT_AUTHORIZED = 9;

	/**
	 * Constant to indicate that the request failed due register error
	 */
	public static final int ERROR_ID_REGISTER_ERROR = 10;

	/**
	 * Method to get the error source.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 * 
	 * @return the errorSource - could be any one of {@link #ERROR_SOURCE_CMDC},
	 *         {@link #ERROR_SOURCE_PROMOTION_ENGINE},
	 *         {@link #ERROR_SOURCE_RECOMMENDATION_ENGINE},
	 *         {@link #ERROR_SOURCE_TRAXIS_WEB},{@link #ERROR_SOURCE_TWC},
	 *         {@link #ERROR_SOURCE_HOME_NETWORK}
	 */
	public int getErrorSource();

	/**
	 * Method to get the error ID.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 * 
	 * @return the errorID - could be any one of {@link #ERROR_ID_BAD_REQUEST}
	 *         , {@link #ERROR_ID_DATA_COMMS_ERROR},
	 *         {@link #ERROR_ID_DATA_UNAVAILABLE}, {@link #ERROR_ID_GENERAL} or
	 *         if {@link #getErrorSource()} is
	 *         {@link #ERROR_SOURCE_HOME_NETWORK} then error constants
	 *         corresponding to UPNP
	 */
	public int getErrorID();

	/**
	 * Method to get the error description.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 * 
	 * @return the errorDesc
	 */
	public String getErrorDescription();
}
//[FEATURE_GLOBAL_SEARCH_END]//