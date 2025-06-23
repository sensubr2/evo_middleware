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
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  SearchFilterMask.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

public interface SearchFilterMask {

	public static final long FILTER_MASK_NONE = 0x000000;
	public static final long FILTER_MASK_SEARCH_STRING = 0x000001;
	public static final long FILTER_MASK_CRITERIA_FLAGS = 0x000002;
	public static final long FILTER_MASK_SEARCH_FIELD = 0x000004;
	public static final long FILTER_MASK_MAIN_CATEGORY = 0x000008;
	public static final long FILTER_MASK_START_TIME = 0x000010;
	public static final long FILTER_MASK_END_TIME = 0x000020;
	public static final long FILTER_MASK_CONTENT_TYPE = 0x000040;
	public static final long FILTER_MASK_MAX_PARENTAL_RATING = 0x000080;
	public static final long FILTER_MASK_MIN_PARENTAL_RATING = 0x000100;
	public static final long FILTER_MASK_MAX_STAR_RATING = 0x000200;
	public static final long FILTER_MASK_MIN_STAR_RATING = 0x000400;
	public static final long FILTER_MASK_CURRENCY_CODE = 0x000800;
	public static final long FILTER_MASK_CATALOGUE_ID = 0x001000;
	public static final long FILTER_MASK_CLASSIFICATION_ID = 0x002000;
	public static final long FILTER_MASK_POSTER_CLASSIFICATION_ID = 0x004000;
	public static final long FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID = 0x008000;
	public static final long FILTER_MASK_END_RELEASE_YEAR = 0x010000;
	public static final long FILTER_MASK_START_RELEASE_YEAR = 0x020000;
	public static final long FILTER_MASK_AUDIO_LANG = 0x040000;
	public static final long FILTER_MASK_SUBTITLE_LANG = 0x080000;
	public static final long FILTER_MASK_BROADCASTER = 0x100000;
	public static final long FILTER_MASK_COUNTRY_OF_PRODUCTION = 0x200000;
	public static final long FILTER_MASK_SERVICE_LOCATOR_LIST = 0x400000;
	public static final long FILTER_MASK_REGION_ID = 0x800000;
	public static final long FILTER_MASK_PROFILE_ID = 0x1000000;
	public static final long FILTER_MASK_GROUP_CONTENT_LOCATOR = 0x2000000;
	public static final long FILTER_MASK_OFFER_ID = 0x4000000;
	public static final long FILTER_MASK_SUBSCRIPTION_ENTITLEMENT = 0x8000000;
	public static final long FILTER_MASK_SUB_CATEGORY = 0x10000000;
	public static final long FILTER_MASK_DLNA_ITEM_TYPE = 0x20000000;
	public static final long FILTER_MASK_SEARCH_DEVICE = 0x40000000;
	public static final long FILTER_MASK_JUMP_STRING = 0x80000000L;
	public static final long FILTER_MASK_SKIP_COUNT = 0x100000000L;
	public static final long FILTER_MASK_CIRCULAR_MODE = 0x200000000L;
	public static final long FILTER_MASK_AUDIO_OR_SUBTITLE_LANG = 0x400000000L;
	public static final long FILTER_MASK_ENTITLEMENT = 0x800000000L;
	public static final long FILTER_MASK_DVR_FILTERS = 0x1000000000L;
	public static final long FILTER_MASK_EXPIRY_DATE = 0x2000000000L;
	public static final long FILTER_MASK_CHANNEL_NUMBER = 0x4000000000L;
	public static final long FILTER_MASK_VIEWED_CONTENT = 0x8000000000L;
	public static final long FILTER_MASK_DISK_STORE_TYPE = 0x10000000000L;
	public static final long FILTER_MASK_CONTENT_LOCATOR_LIST = 0x20000000000L;
	public static final long FILTER_MASK_RECOMMENDATION_PARAMS = 0x40000000000L;
	public static final long FILTER_MASK_SEARCH_DIRECTION = 0x80000000000L;
	public static final long FILTER_MASK_CLASSIFICATION_KEYS = 0x100000000000L;
	public static final long FILTER_MASK_PURCHASABLE_PROPERTY = 0x200000000000L;
	public static final long FILTER_MASK_ORIGIN_FILTER_LIST = 0x400000000000L;
	public static final long FILTER_MASK_RESULT_ELEMENT_TYPE = 0x800000000000L;
	public static final long FILTER_MASK_GROUP_TYPE = 0x1000000000000L;
	public static final long FILTER_MASK_COLLAPSED_INFO = 0x2000000000000L;
	public static final long FILTER_MASK_GRID_ITEM_TYPE = 0x4000000000000L;
	public static final long FILTER_MASK_PURCHASE_HISTORY_PARAMS = 0x8000000000000L;
	public static final long FILTER_MASK_EPG_INFO_MASK = 0x10000000000000L;
	public static final long FILTER_MASK_GRID_QUERY_DIRECTION_MASK = 0x20000000000000L;
	public static final long FILTER_MASK_OFFER_TYPE = 0x40000000000000L;
	public static final long FILTER_MASK_SERVICE_FILTERS = 0x80000000000000L;
	public static final long FILTER_MASK_JUMP_LOCATOR = 0x100000000000000L;
	public static final long FILTER_MASK_THUMBNAIL_URL_TYPE = 0x200000000000000L;
	public static final long FILTER_MASK_HAS_PARENT_GROUP = 0x400000000000000L;
	public static final long FILTER_MASK_EPISODE_NUMBER = 0x800000000000000L;
	public static final long FILTER_MASK_SEASON_NUMBER = 0x1000000000000000L;
	public static final long FILTER_MASK_CMDC_CONTENT_LOCATOR = 0x2000000000000000L;
	public static final long FILTER_MASK_ARCHIVED_CONTENT = 0x4000000000000000L;
}
//[FEATURE_GLOBAL_SEARCH_END]//

