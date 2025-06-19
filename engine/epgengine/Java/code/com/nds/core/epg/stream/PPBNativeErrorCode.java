/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             						*
 *                                                                             									*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       					*
 * without whose prior written permission its contents must not be published,  					*
 * adapted or reproduced in any form or disclosed or issued to any third party.				*
 ********************************************************************************
 *                                                                             									*
 *  Project Name        		:  VMEngine                                            						*
 *  Task/Module Name    	:  com.nds.core.epg.stream									*
 *  File Name           		:  PPBNativeErrorCode.java       							       *
 *  Author             			:  Kirti Kitekar                              							*
 *  Originated         	       :							                  					*
 *                                                                             									*
 *  Description         		:  Interface to deal with Xstatus in streaming  module	 			*
 *                                                                           									*
 *                                                                             									*
 ********************************************************************************
 *                                                                             									*
 *  Last Modification  (Ref. PVCS for Modification History)                    						*
 *  -----------------------------------------------------------------------------	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Jan 17th 2008  		$ 					*
 *                                                                             									*
 ****************************************************************************** */

package com.nds.core.epg.stream;

/**
 * Interface which maps the native Progressive Playback module related Error codes.
 */

public interface PPBNativeErrorCode {

	/**
	 * This field is used to specify the prog_id is doesn't exist.
	 * 
	 */
	public static final int  NO_SUCH_EVENT = -21;

	/**
	 * This field is used to specify the handle is not valid.
	 * 
	 */
	public static final int  INVALID_HANDLE = -42;
	
	/**
	 * This field is used to specify the Monitor list is full.
	 * 
	 */
	public static final int  MONITOR_LIST_FULL = -53;
	
	/**
	 * This field is used to specify that, this is not a PDL item.
	 * 
	 */
	public static final int  NOT_DOWNLOAD_EVENT = -43;

	/**
	 * This field is used to specify that, there is already enough content to play.
	 * 
	 */
	public static final int  ENOUGH_CONTENT_TO_PLAY = -109;
	

}

