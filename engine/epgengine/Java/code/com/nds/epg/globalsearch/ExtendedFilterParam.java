//[FEATURE_GLOBAL_SEARCH_START]//
/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.globalsearch								*
 *  File Name           :  ExtendedFilterParam.java								*
 *  Author              :  ShrinivasK				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Extended search filters for GS						*
 ****************************************************************************** */
package com.nds.epg.globalsearch;

/**
 *
 * <code>ExtendedFilterParam</code> provides application, interfaces to set the
 * additional filter parameters along with {@link SearchFilter}.
 *
 */
public interface ExtendedFilterParam {

	/**
	 * Constant to indicate {@link ExtendedFilterParam} is of type
	 * {@link RecommendationFilterParam}.
	 */
	public static final int FILTER_PARAM_TYPE_RECOMMENDATION = 0x000001;

	/**
	 * Constant to indicate {@link ExtendedFilterParam} is of type
	 * {@link DLNAFilterParam}.
	 */
	public static final int FILTER_PARAM_TYPE_DLNA = 0x000002;

	/**
	 * Constant to indicate {@link ExtendedFilterParam} is of type
	 * {@link PurchaseHistoryFilterParam}.
	 */
	public static final int FILTER_PARAM_TYPE_PURCHASE_HISTORY = 0x000003;

	/**
	 * Used to get the type information from the ExtendedFilterParam object.
	 *
	 * @return
	 * 			ExtendedFilterParam type.
	 * 			Possible values - {@link #FILTER_PARAM_TYPE_RECOMMENDATION} <br>
	 * 							  {@link #FILTER_PARAM_TYPE_DLNA} <br>
	 *							  {@link #FILTER_PARAM_TYPE_PURCHASE_HISTORY}
	 *
	 */

	public int getParamType();
}
//[FEATURE_GLOBAL_SEARCH_END]//
