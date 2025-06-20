/******************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
 *
 *  Project Name        :  Ads substitution to STB
 *  Task/Module Name    :  Proj.com.nds.core.adssubst
 *  File Name           :  DAISDKDiagnosticsType.java
 *  Author              :  Surya Surampudi
 *  Originated          :
 *  Description         :  Please note that this is 1:1 mapping of
 *                         DAI_SDK_DIAGNOSTICS_TYPE in adssubst.h,
 *                         in case of any change in dai-sdk enum,
 *                         this also needs to be updated  *
 ******************************************************************************/
//[FEATURE_IRIS_CLIENT_START]//
//[FEATURE_IRIS_SCREEN_START]//
package com.nds.core.adssubst;

public interface DAISDKDiagnosticsType {
	/**
	 * Retrieve the Latest version of Stored Attributes Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_ATTRIBUTE = 0;

	/**
	 *  Retrieve the Latest version of Stored Target Profile Expression Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_EXPRESSION = 1;

	/**
	 *  Retrieve the Latest version of Stored Campaigns Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_CAMPAIGN = 2;

	/**
	 *  Retrieve the history of all target events
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_TARGET_STATS = 3;

	/**
	 *  Retrieve the Ad Asset status Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_ASSET_STATUS = 4;

	/**
	 *  Retrieve the Latest version of Stored Rule Payload Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_RULE = 5;

	/**
	 *  Retrieve the Latest version of Stored Splice Message Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_SPLICE = 6;

	/**
	 *  Retrieve the Stored SA selection Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_SA_SELECTION = 7;

	/**
	 *  Retrieve the Stored Reporting Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_REPORTING = 8;

	/**
	 *  Retrieve the Stored DAI Components Thread Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_THREADS = 9;
	
	/**
	 *  Retrieve the MPL states Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_MPL_PROFILE = 10;

	/**
	 *  Retrieve the Threads stack information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_THREADS_STACK_INFO = 11;

	/**
	 *  Retrieve the Memory pool information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_MEMPOOL_INFO = 12;

	/**
	 *  Retrieve the proc fs information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_PROCFS = 13;

	/**
	 *  Retrieve the Thread events information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_THREAD_EVENTS = 14;

	/**
	 *  Retrieve the Session states information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_SESSION_STATES = 15;

    /**
     * Retrieve the Stored D1 descriptors Information
     */	
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_D1_INFO = 16;

    /**
     * Retrieve the Stored D2 descriptors Information
     */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_D2_INFO = 17;
	
    /**
     * Retrieve the SCD stats Information
     */	
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_SCD_STATS = 18;
	
	/**
	 * Retrieve the partial assets stats Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS = 19;
	
	/**
	 * Retrieve the failed assets stats Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS = 20;

	/**
	 * Retrieve the process Information
	 */
	public static final int DAI_SDK_DIAGNOSTICS_TYPE_PROCESS_INFO = 21;

	/**
	 * Retrieve the CWT channel list Information
	 */
	public static final int DAI_SDK_CWT_CHANNEL_LIST_DIAGNOSTICS = 22;

	/**
	 * Retrieve the CWT white list Information
	 */
	public static final int DAI_SDK_CWT_WHITE_LIST_DIAGNOSTICS = 23;

}
//[FEATURE_IRIS_SCREEN_END]//
//[FEATURE_IRIS_CLIENT_END]//