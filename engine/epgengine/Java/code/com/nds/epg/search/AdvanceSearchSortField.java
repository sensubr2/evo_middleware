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
 *  File Name           :  AdvanceSearchSortField.java          						*
 *  Author              :  Mohan T					                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to define various sort types	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */


package com.nds.epg.search;


public class AdvanceSearchSortField
	{
	public static final int SORT_FIELD_INVALID = -1;
	
	/**
	 * Sort Field as None 
	 */
	public static final int SORT_NONE		 = 0x0;
	
	/**
	 * Sort Field as Event Name 
	 */
	public static final int SORT_BY_EVENT_NAME 		 = 0x01;
	
	/**
	 * Sort Field as Event Genre 
	 */
	public static final int SORT_BY_EVENT_GENRE		 = 0x02;
	
	/**
	 * Sort Field as Event Synopsis 
	 */
	public static final int SORT_BY_EVENT_SYNOPSIS 	 = 0x03;
	
	/**
	 * Sort Field as Event Content 
	 */
	public static final int SORT_BY_EVENT_CONTENT		 = 0x04;

	/**
	 * Sort Field as Event Rating 
	 */
	public static final int SORT_BY_EVENT_RATING		 = 0x05;

	/**
	 * Sort Field as Event Time
	 */
	public static final int SORT_BY_EVENT_TIME		 = 0x06;
	
}

