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
 *  Task/Module Name    :  com.nds.core.epg.globalsearch						*
 *  File Name           :  DLNAFilterParam.java									*
 *  Author              :  ShrinivasK				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  DLNA search filters for GS							*
 ********************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.DLNAFilterParamImpl;

/**
 * 
 * <code>DLNAFilterParam</code> provides application, interfaces to set the
 * DLNA specific filter parameters. <br>
 *
 */
public abstract class DLNAFilterParam implements ExtendedFilterParam {
	/**
	 * Constant to specify DLNA Param is a search location (server URI)
	 */
	public static final int PARAM_TYPE_SEARCH_LOCATION_URL = 0x000001;
	/**
	 * Constant to specify DLNA Param is item type {@link DLNASearchItemType}
	 */
	public static final int PARAM_TYPE_DLNA_ITEM_TYPE = 0x000002;

	/**
	 * protected constructor
	 */
	protected DLNAFilterParam() {
		/* Default constructor */
	}
	
	/**
	 * Method to return the instance of <code>DLNAFilterParam</code>.
	 * 
	 * @return RecommendationFilterParam instance.
	 */
	public static DLNAFilterParam getDLNAFilterParam() {
		return new DLNAFilterParamImpl();
	}

	/**
	 * Method to set source specific search filters like, search path, item
	 * types etc. This function accepts different type of parameters like
	 * {@link PARAM_TYPE_SEARCH_LOCATION_URL} & {@linkPARAM_TYPE_DLNA_ITEM_TYPE}
	 * . if (type equal to {@link PARAM_TYPE_DLNA_ITEM_TYPE}) Application need
	 * to set the type of item that need to be searched for, it should be of
	 * Integer type. Example in case if source is DLNA, type will be one of this
	 * {@link DLNASearchItemType} If (type equal to
	 * {@link PARAM_TYPE_SEARCH_LOCATION_URL}) Application need to set the
	 * search location. In case of DLNA it will be control url, object id and
	 * device udn concatenated with delimiter ##, ie device udn ## control url
	 * ## object id. Example if control url is "10.20.3.44\content\root", object
	 * id is "\0\01\02\\05" and udn is "7c3ceabd-38f1-3049", EPG need to pass
	 * "7c3ceabd-38f1-3049##10.20.3.44\content\root##\0\01\02\\05"
	 * 
	 * @param SearchParam
	 *            SearchParam can be array of string pointing to different
	 *            search locations or integer specifying the item type mask
	 * @param paramType
	 *            This holds the type of parameter that is passed.
	 */
	public abstract void setParam(int paramType, Object searchParam[]);

	/**
	 * Method to get source specific search filters like, search path, item
	 * types etc.
	 *
	 * @param paramType
	 *            Type specifies the type of information application need to
	 *            retrieve, PARAM_TYPE_DLNA_ITEM_TYPE or
	 *            PARAM_TYPE_SEARCH_LOCATION_URL.
	 */
	public abstract Object[] getParam(int paramType);
}
//[FEATURE_GLOBAL_SEARCH_END]//