//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  ExtendedSearchParam.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.ExtendedSearchParamImpl;

/**
 * @deprecated replaced by {@link DLNAFilterParam} <br>
 * ExtendedSearchParam provides an interface to application to set the search
 * server path and item types.
 */
public abstract class ExtendedSearchParam {

	/**
	 * used when setting the search location
	 */
	public static final int PARAM_TYPE_SEARCH_LOCATION_URL = 0x000001;
	/**
	 * used when setting item type
	 */
	public static final int PARAM_TYPE_DLNA_ITEM_TYPE = 0x000002;

	/**
	 * constructor
	 */
	protected ExtendedSearchParam() {
		/* Default constructor */
	}

	/**
	 * Method to get the <code>ExtendedSearchParam</code> object with default
	 * values.
	 *
	 * @return <code>ExtendedSearchParam</code> object.
	 *
	 */
	public static ExtendedSearchParam getExtendedSearchParam() {
			return new ExtendedSearchParamImpl();
	}

	/**
	 * Method to set source specific search filters like, search path, item
	 * types etc. This function accepts different type of parameters like
	 * {@link PARAM_TYPE_SEARCH_LOCATION_URL} & {@linkPARAM_TYPE_DLNA_ITEM_TYPE}. if (type
	 * equal to {@link PARAM_TYPE_DLNA_ITEM_TYPE}) Application need to set the type of
	 * item that need to be searched for, it should be of Integer type. Example
	 * in case if source is DLNA, type will be one of this
	 * {@link DLNASearchItemType} If (type equal to
	 * {@link PARAM_TYPE_SEARCH_LOCATION_URL}) Application need to set the search
	 * location. In case of DLNA it will be control url, object id and device
	 * udn concatenated with delimiter ##, ie device udn ## control url ##
	 * object id. Example if control url is "10.20.3.44\content\root", object id
	 * is "\0\01\02\\05" and udn is "7c3ceabd-38f1-3049", EPG need to pass
	 * "7c3ceabd-38f1-3049##10.20.3.44\content\root##\0\01\02\\05"
	 *
	 * @param SearchParam
	 *            As of now SearchParam can be array of string pointing to
	 *            different search locations or integer specifying the item type
	 *            mask
	 * @param paramType
	 *            This holds the type of parameter that is passed.
	 * @throws IllegalArgumentException
	 *             If type is not valid or DLNASearchItemType passed is not valid.
	 *           NullPointerException
	 *             If input parameter is null.
	 */
	public abstract void setExtendedParam(int paramType, Object searchParam[])
			throws IllegalArgumentException, NullPointerException;

	/**
	 * Method to get source specific search filters like, search path, item
	 * types etc.
	 *
	 * @param paramType
	 *            Type specifies the type of information application need to
	 *            retrieve, PARAM_TYPE_DLNA_ITEM_TYPE or
	 *            PARAM_TYPE_SEARCH_LOCATION_URL.
	 */
	public abstract Object[] getExtendedParam(int paramType);
}
//[FEATURE_GLOBAL_SEARCH_END]//