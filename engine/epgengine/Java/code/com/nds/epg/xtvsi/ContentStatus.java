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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  ContentStatus.java	                				*
 *  Author              :  Latish Gianchandani                                	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:30  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface provides the Booking types.
 */
public interface ContentStatus {

	/**
	 * This field will indicate that the event content status is invalid.
	 */
	public static final int ILLEGAL = 0;

	/**
	 * This field will indicate that the content is not available on disk.
	 */
	public static final int NO_CONTENT = 1;

	/**
	 * This field indicates that the event content is partially available on
	 * disk.
	 */
	public static final int PARTIAL = 2;

	/**
	 * This field indicates that the event content is completely available on
	 * disk.
	 */
	public static final int COMPLETE = 3;

	/**
	 * This field indicates that the event content on disk is corrupted.
	 */
	public static final int CORRUPTED = 4;
}

