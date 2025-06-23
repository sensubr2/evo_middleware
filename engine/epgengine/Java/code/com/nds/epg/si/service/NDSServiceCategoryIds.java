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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  NDSServiceCategoryIds.java         					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.service;

/**
 * The <code>NDSServiceCategoryIds</code> provides a list of service
 * categories as per the Broadcaster Specfication (NDS defined private desriptor
 * for these information).
 * 
 */
public interface NDSServiceCategoryIds {
	// This list must be kept in sync with the one in APP Engine.
	/**
	 * Service category is not defined for the service.
	 */
	public static final int SVC_CATEGORY_NONE = 0;

	/**
	 * Type of the service category 1.
	 */
	public static final int SVC_CATEGORY_TYPE_1 = 1;

	/**
	 * Type of the service category 2.
	 */
	public static final int SVC_CATEGORY_TYPE_2 = 2;

	/**
	 * Type of the service category 3.
	 */
	public static final int SVC_CATEGORY_TYPE_3 = 3;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_4 = 4;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_5 = 5;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_6 = 6;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_7 = 7;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_8 = 8;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_9 = 9;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_10 = 10;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_11 = 11;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_12 = 12;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_13 = 13;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_14 = 14;

	/**
	 * Type of the service category, allocated for future use.
	 */
	public static final int SVC_CATEGORY_TYPE_15 = 15;
}
