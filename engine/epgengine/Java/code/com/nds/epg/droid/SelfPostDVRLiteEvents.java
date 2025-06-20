/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             					    *
*                                                                             								    *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						    *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				    *
* without whose prior written permission its contents must not be published,  				    *
* adapted or reproduced in any form or disclosed or issued to any third party.			    *
*******************************************************************************
*                                                                             								    *
*  Project Name        	:  EPGEngine                                            						    *
*  Task/Module Name   	:  com.nds.epg.droid			                        				    *
*  File Name           	:  SelfPostDVRLiteEvents.java                           					    *
*  Author              		:  TusharP                                        							    *
*  Originated          	:                                              								    *
*                                                                             								    *
*  Description         	:                                                      							    *
*                                                                           									    *
*                                                                             								    *
*******************************************************************************
*                                                                             								    *
*  Last Modification  (Ref. PVCS for Modification History)                    					    *
*  -------------------------------------------------------                    		    *
*  $Revision:   1.0  $$Author:   tusharp  $$Date:   Jul 13 2009 17:30:34  $ 				    *
*                                                                             								    *
******************************************************************************/

package com.nds.epg.droid;


public class SelfPostDVRLiteEvents{

	/*
	 * Droid self post event id start offset for DVR Lite
	 */
	public static final int SELF_POST_DVR_LITE_START_OFFSET = SelfEventPoster.SELF_POST_EVENT_START_OFFSET + 0x100;
	
	public static final int SELF_POST_DVR_LITE_EVENT_DISK_NOT_COMPATIBLE = SELF_POST_DVR_LITE_START_OFFSET + 1;

	public static final int SELF_POST_DVR_LITE_EVENT_PVR_STATUS_ACTIVE = SELF_POST_DVR_LITE_START_OFFSET + 2;
	
	public static final int SELF_POST_DVR_LITE_EVENT_FORMAT_ERROR_OCCURED = SELF_POST_DVR_LITE_START_OFFSET + 3;
}

