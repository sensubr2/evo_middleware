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
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  PurchaseHistoryFilterTypes.java
 *  Author              :  Roshini Hegde
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>PurchaseHistoryFilterTypes</code> interface provides different filter types to
 * application for requesting the Purchase History related content.
 */
public interface PurchaseHistoryFilterTypes {

	/**
	 * Constant to indicate that the filter type is Device ID. <br>
	 * <B> NOTE: </B> Device ID is a <B> Mandatory </B> filter parameter for
	 * <b>ONLY</b> <i>HEP History</i>.
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Long} object as the corresponding value for it.
	 * </p>
	 */
	public static final int DEVICE_ID = 0;

	/**
	 * Constant to indicate that the filter type is Start date. Start date is
	 * the date from which user wants the purchase history data. Start date will
	 * be the time in seconds elapsed since Jan 1, 1970. If Start date is not
	 * mentioned by Application, then by default Start date would be 30 days
	 * before the present date.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Long} object as the corresponding value for it. <br>
	 * </p>
	 */
	public static final int START_DATE = 1;
}

//[FEATURE_GLOBAL_SEARCH_END]//
