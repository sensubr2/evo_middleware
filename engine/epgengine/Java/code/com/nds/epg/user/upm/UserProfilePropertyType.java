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
 *  File Name           :  UserProfilePropertyType.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Interface to provide different User Profile Property types.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfilePropertyType</code> provides different request types to
 * application for requesting the user data.
 */
public interface UserProfilePropertyType {

	/**
	 * Property type, user rating
	 */
	public static final int PROPERTY_TYPE_USER_RATING = 1;

	/**
	 * Property type, House hold ID info
	 */
	public static final int PROPERTY_TYPE_HOUSE_HOLD_ID = 2;

	/**
	 * Property type, CMDC server Info
	 */
	public static final int PROPERTY_TYPE_CMDC_SERVER_INFO = 3;

	/**
	 * Property type, UPM server Info
	 */
	public static final int PROPERTY_TYPE_UPM_SERVER_INFO = 4;

	/**
	 * Property type, PPS server Info
	 */
	public static final int PROPERTY_TYPE_PPS_SERVER_INFO = 5;

	/**
	 * Property type, nPVR subscription Info
	 */
	public static final int PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO = 6;

	/**
	 * Property type, VOD Catalog ID Info
	 */
	public static final int PROPERTY_TYPE_VOD_CATALOG_ID = 7;

	/**
	 * Property type, PRM server Info
	 */
	public static final int PROPERTY_TYPE_PRM_SERVER_INFO = 8;

    /**
     * Property type,CMDC region ID
     */
    public static final int PROPERTY_TYPE_CMDC_REGION_ID = 9;

    /**
    * Property type, TBR subscription Info
    */
    public static final int PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO = 10;

	/**
	 * Property type, disk quota Info
	 */
	public static final int PROPERTY_TYPE_DISK_QUOTA_INFO = 11;

	/**
	 * Property type, tuner quota Info
	 */
	public static final int PROPERTY_TYPE_TUNER_QUOTA_INFO = 12;

    /**
    * Property type, Restart subscription Info
    */
    public static final int PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO = 13;

	/**
	 * Property type, user rating post
	 */
	public static final int PROPERTY_TYPE_USER_RATING_POST = 14;


}
//[FEATURE_DUPM_SUPPORT_END]//

