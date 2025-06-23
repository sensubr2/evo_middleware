/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  OIGConstants.java       	                  	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Constatnts used in OIG package					  	*
 *                                                                             	*
 ********************************************************************************/

//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

import com.nds.core.ip.OCTUpdateListener;

/**
 * This class holds the list of constants that are used for the OIG query. This class
 * must be update when a new OIG query needs to be supported.
 *
 */
public interface OIGConstants {

	public static final String CLASS_CLASSIFICATION = "CI";

	public static final String METHOD_CLASSIFICATION_GETLIST = "GL";

	public static final String METHOD_CLASSIFICATION_GETATTRIBUTES = "GA";

	public static final String METHOD_CLASSIFICATION_GETINFO = "GI";

	public static final String CLASS_ASSET = "AI";

	public static final String METHOD_ASSET_LIST = "GL";

	public static final String METHOD_ASSET_EXTENDEDINFO = "GI";

	public static final String METHOD_ASSET_EXTENDEDINFOEX = "GT";

	public static final String METHOD_ASSET_DELIVERYINFO = "GD";

	public static final String METHOD_ASSET_DELIVERYINFOEX = "GE";

	public static final String METHOD_ASSET_MEDIALIST = "GM";

	public static final String METHOD_ASSET_MEDIALISTDESC = "GN";

	public static final String METHOD_ASSET_PROVIDERLIST = "GP";

	public static final String METHOD_ASSET_OFFERS = "GO";

	public static final String METHOD_ASSET_FECM = "GF";

	public static final String METHOD_ASSET_FECMEX = "GX";

	public static final String CLASS_GROUP = "GI";

	public static final String METHOD_GROUP_ASSETS = "GA";

	// Temporarily changes the CLASS_KEYWROD to AI but actual is KI
	public static final String CLASS_KEYWORD = "AI";

	public static final String METHOD_KEYWORD_LIST = "GK";

	public static final String METHOD_KEYWORD_CREDITLIST = "GC";

	public static final String CLASS_CATALOGUE = "VI";

	public static final String METHOD_CATALOGUE_ID = "GI";

	public static final String CLASS_MEDIA_INFORMATION = "MI";

	public static final String METHOD_MEDIA_DESCR_LIST = "GD";

	public static final String METHOD_MEDIA_LIST = "GL";

	public static final String METHOD_MEDIA_LIST_EX = "GE";

	public static final String CLASS_PING = "PI";

	public static final String METHOD_IS_ALIVE = "IA";

	public static final String SEPERATOR = "/";

	public static final String VOD_ROOT = "/VOD/";

	public static final String OIG_ROOT = "/OIG/";

	// Direction Constants
	public static final byte FETCH_DIRECTION_FORWARD = 0; // forward

	public static final byte FETCH_DIRECTION_BACKWARD = 1;// backward

	// Classification type
	public static final byte CLASSIFICATION_TYPE_ALL = 0;

	public static final byte CLASSIFICATION_TYPE_GENRE = 1;

	public static final byte CLASSIFICATION_TYPE_CONTENT_TYPE = 2;

	public static final byte CLASSIFICATION_TYPE_CREDITS = 3;

	public static final byte CLASSIFICATION_TYPE_RANKING = 4;

	public static final byte CLASSIFICATION_TYPE_PARENTAL_RATING = 5;

	public static final byte CLASSIFICATION_TYPE_LABEL = 6;

	public static final byte CLASSIFICATION_TYPE_ATOZ = 7;

	public static final byte CLASSIFICATION_TYPE_MEDIA = 8;

	public static final byte CLASSIFICATION_TYPE_RANK = 9;

	public static final byte CLASSIFICATION_TYPE_EDITORIALLY_CONTROLLED = 10;

	// credit types
	public static final byte CREDIT_TYPE_ORGANISATION = 2;

	public static final byte CREDIT_TYPE_CHARACTER = 1;

	public static final byte CREDIT_TYPE_PERSON = 0;

	// Indicates that the size of Request bytes should be in mulitples of this.
	public static final byte REQUEST_SIZE_MULTIPLIER = 3;

	// Request Constants
	public static final byte REQUEST_TYPE_CATALOGUE_ID = 1;

	public static final byte REQUEST_TYPE_CLASSIFICATION_LIST = 2;

	public static final byte REQUEST_TYPE_CLASSIFICATION_ATTRIBUTE_LIST = 3;

	public static final byte REQUEST_TYPE_CLASSIFICATION_INFO = 4;

	public static final byte REQUEST_TYPE_ASSET_LIST = 5;

	public static final byte REQUEST_TYPE_ASSET_EXINFO = 6;

	public static final byte REQUEST_TYPE_ASSET_EXINFO_EX = 7;

	public static final byte REQUEST_TYPE_ASSET_DELINFO = 8;

	public static final byte REQUEST_TYPE_ASSET_DELINFO_EX = 9;

	public static final byte REQUEST_TYPE_ASSET_MEDIA_LIST = 10;

	public static final byte REQUEST_TYPE_ASSET_MEDIA_DESC_LIST = 11;

	public static final byte REQUEST_TYPE_PROVIDER_LIST = 12;

	public static final byte REQUEST_TYPE_ASSET_OFFER_LIST = 13;

	public static final byte REQUEST_TYPE_ASSET_FECM = 14;

	public static final byte REQUEST_TYPE_ASSET_FECM_EX = 15;

	public static final byte REQUEST_TYPE_GROUP_ASSET_LIST = 16;

	public static final byte REQUEST_TYPE_CREDIT_LIST = 17;

	public static final byte REQUEST_TYPE_KEYWORD_LIST = 18;

	// Media Information list
	public static final byte REQUEST_TYPE_MEDIA_LIST = 19;

	public static final byte REQUEST_TYPE_MEDIA_DESC_LIST = 20;

	public static final byte REQUEST_TYPE_MEDIA_EX_LIST = 21;

	public static final byte REQUEST_TYPE_OIG_SERVER_PING = 22;

	// ping request constants
	/**
	 * For Internal Use
	 */
	public static final byte SERVER_SHUTTING_DOWN = 3;

	/**
	 * For internal Use
	 */
	public static final byte SERVER_READY = 2;

	public static final byte SERVER_BOOTING = 1;

	public static final byte SERVER_NOT_RUNNING = 0;

	// Asset Constants

	public static final byte SORT_BY_NAME_BRAND = 0;// Sort by Name and Brand

	public static final byte SORT_BY_BRAND_NAME = 1;// Sort by Brand and Name

	public static final byte SORT_BY_RANK = 2;// Sort by Rank

	public static final byte SEARCH_BY_LOCATOR = 0; // Search using seed to locate assets

	public static final byte SEARCH_BY_STRING = 1; // Search using String to locate assets

	public static final byte SEARCH_TYPE_NONE = 0; // No filter

	public static final byte SEARCH_TYPE_NAME = 1; // Filter by Brand/Asset name

	public static final byte SEARCH_TYPE_PERSON = 2; // Filter by person data

	public static final byte SEARCH_TYPE_CHARACTERDATA = 3;// Filter by character data

	public static final byte SEARCH_TYPE_ORGANISATION = 4;// Filter by organisation data

	public static final byte SEARCH_TYPE_KEYWORD = 5;// Filter by Keyword

	public static final byte ASSET_TYPE_SINGLE = 0;// Single Assets

	public static final byte ASSET_TYPE_COLLAPSED = 1; // Collapsed Assets

	public static final byte ASSET_TYPE_COLLECTION = 2; // Collection Asset

	public static final byte ASSET_TYPE_GROUP = 3;// Group asset

	public static final byte ASSET_GROUP_ALL = 0; // All group types

	public static final byte ASSET_GROUP_SERIES = 1;// Series group

	public static final byte ASSET_GROUP_PUSH = 2;// Push group

	public static final byte ASSET_GROUP_PULL = 3; // Pull group

	public static final byte ASSET_GROUP_PUSH_VOD = 4;// Push VOD group

	public static final byte ASSET_SUBGROUP_UNDEFINED = 0; // Undefined

	public static final byte ASSET_SUBGROUP_SEQUENTIAL_CLOSED = 1;// sequential closed sugroup

	public static final byte ASSET_SUBGROUP_SEQUENTIAL_OPENED = 2;// sequential opened subgroup

	public static final byte ASSET_SUBGROUP_OPEN = 3; // open subgroup

	public static final byte ASSET_TYPE_FILTER_ALL = 0;

	public static final byte ASSET_TYPE_FILTERSINGLE_AND_COLLAPSED = 1;

	public static final byte ASSET_TYPE_FILTER_COLLECTION = ASSET_TYPE_COLLECTION;

	public static final byte ASSET_TYPE_FILTER_CGROUP = ASSET_TYPE_GROUP;

	// Media COnstants
	public static final byte MEDIA_FILTER_ALL = 0;

	public static final byte MEDIA_FILTER_RELATED = 82;

	public static final byte MEDIA_FILTER_PRESENTATION = 80;

	public static final int MEDIA_INFO_SUBTYPE_POSTER = 1;

	public static final int MEDIA_INFO_SUBTYPE_TRAILER = 2;

	public static final int MEDIA_INFO_SUBTYPE_THUMBNAIL = 3;

	public static final int SERVER_LIST_ACQUIRED = OCTUpdateListener.NEW_OCT_ACQUIRED;

	public static final int SERVER_LIST_NOT_ACQUIRED = 1;

	public static final int ASSET_PURCHASE_FAILED = 100;

	public static final int ASSET_ALREADY_PURCHASED = 101;

	public static final int ASSET_NOT_PURCHASABLE = 102;

	public static final int ASSET_PURCHASE_NOT_VALID = 103;

	public static final int ASSET_PPV_SLOTS_FULL = 104;

	public static final int ASSET_PURCHASE_NOT_AUTHORIZED = 105;

	public static final int ASSET_PURCHASE_SUCESSFULL = 106;
}
//[FEATURE_IP_OIG_CLIENT_END]//
