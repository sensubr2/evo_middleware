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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.search									*
 *  File Name           :  AdvanceSearchField.java          						*
 *  Author              :  Mohan T					                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to define various search fields          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.search;

public class AdvanceSearchField {
	/**
	 * Search Field as Event Name
	 */
	public static final int SEARCH_FIELD_EVENT_NAME = 0x01;

	/**
	 * Search Field as Event Synopsis
	 */
	public static final int SEARCH_FIELD_EVENT_SYNOPSIS = 0x02;

	/**
	 * Search Field as Event Genre
	 */
	public static final int SEARCH_FIELD_EVENT_GENRE = 0x04;

	/**
	 * Search Field as Event Content
	 */
	public static final int SEARCH_FIELD_EVENT_CONTENT = 0x08;

	/**
	 * Search Field as Event Rating
	 */
	public static final int SEARCH_FIELD_EVENT_RATING = 0x10;

	/**
	 * Search field used when need to search for events on a particular
	 * time(only current day) Application need to set time using
	 * {@link SearchFilter#setSearchTime} interface.<br>
	 * NOTE: When this mask is used only the time will be considered. This
	 * filter is explicit and cannot be combined with the filter
	 * {@link AdvanceSearchField#SEARCH_FIELD_EVENT_AT_DATE}. This will be
	 * supported in future.
	 */
	public static final int SEARCH_FIELD_EVENTS_AT_TIME = 0x20;

	/**
	 * Search Field as Event Extended Synopsis
	 */
	public static final int SEARCH_FIELD_EVENT_EXT_SYNOPSIS = 0x40;

	/**
	 * Search field used when need to search for events present from given start
	 * date and time upto next 24 Hrs. Application need to set date and time
	 * using {@link SearchFilter#setSearchTime} interface.<br>
	 * NOTE: When this mask is used both the date and time will be considered.
	 * This filter is explicit and cannot be combined with the filter
	 * {@link AdvanceSearchField#SEARCH_FIELD_EVENTS_AT_TIME}. This will be
	 * supported in future.
	 */
	public static final int SEARCH_FIELD_EVENT_AT_DATE = 0x80;

	/**
	 * Maimum possible Search Field Combination. NOTE: This value has to be
	 * modified when new Search Fileds are added.
	 */
	public static final int SEARCH_FIELD_COMBO_MAX_VALUE = 0x8F;

}
