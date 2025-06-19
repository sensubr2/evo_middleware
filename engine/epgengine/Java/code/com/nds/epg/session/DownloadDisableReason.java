//[FEATURE_IP_PDL_START]//
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.session								*
 *  File Name           :  DownloadDisableReason.java  							*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:35:50  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.session;

/**
 * The downloads in system can get disabled due to some error conditions or user
 * request (User requested diabling is not currently supported). This interface
 * lists all the reason codes for downloads being disabled.
 * 
 * @see com.nds.epg.session.PDLSettings#getDownloadDisableReason();
 * 
 */
public interface DownloadDisableReason {
	/**
	 * This download disable reason suggests that downloads are not disabled at
	 * all.
	 */
	public static final int INVALID = 0;

	/**
	 * This download disable reasons suggested that disabling happened due to
	 * some unexpected reason, such as out of memory.
	 */
	public static final int UNEXPECTED = 1;

	/**
	 * This reason suggests that download disable has happened because of user
	 * requested for disabling. For future use.
	 */
	public static final int USER_REQUESTED = 2;

	/**
	 * This reason suggests a problem with smart card, like card removed, card
	 * invalid or others.
	 */
	public static final int CARD_ERROR = 3;

	/**
	 * This reason suggests that downloads have been disabled download session
	 * error.
	 */
	public static final int SESSION_ERROR = 4;

	/**
	 * This reason suggested downloads have been disabled because of disk space
	 * conflict.
	 */
	public static final int DISK_CONFLICT = 5;

	/**
	 * This reason suggested downloads have been disabled becuase network is not
	 * available or newtork cable may be removed.
	 */
	public static final int NETWORK_UNAVILABLE = 6;

	/**
	 * This reason suggests that downloads have been disabled due to system
	 * initialization failure.
	 */
	public static final int SYSTEM_INIT_FAILED = 7;

	/**
	 * This reason suggests that downloads have been disabled as the user is not
	 * entitled to XTV services.
	 */
	public static final int XTV_NOT_ENTITLED = 8;

	/**
	 * This reason suggests that downloads have been disabled as the user is not
	 * entitled to PDL services. For future use.
	 */
	public static final int PDL_NOT_ENTITLED = 9;

	/**
	 * /** This reason suggests that downloads have been disabled as the time
	 * information is not available to STB.
	 */
	public static final int TIME_INFO_UNAVAILABLE = 10;

}
//[FEATURE_IP_PDL_END]//
