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
*  File Name           	:  SelfEventPoster.java                                    					    *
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


/**
 * The <code>SelfEventPoster</code> is a class that is the central
 * point for controlling self posting of all events, required in the test
 * framework of Droid.
 *
 */
public class SelfEventPoster {

	/*
	 * Droid self post event id start offset
	 */
	public static final int SELF_POST_EVENT_START_OFFSET = 0;

	public static final int SELF_POST_OTT_SERVICE_LIST_UPDATE_START_OFFSET= SelfEventPoster.SELF_POST_EVENT_START_OFFSET + 0x200;	
	
	public static final int SELF_POST_SERVICE_LIST_EVENT_STATUS_TIME_OUT = SELF_POST_OTT_SERVICE_LIST_UPDATE_START_OFFSET+ 1;
	
	/**
	* Posts the event, having id "eventId", to the application queue.
	*/
	public void post(int eventId){

		
		natSelfPost(eventId, null);
	}

	/**
	* Posts the event, having id "eventId" and payload "payloadObj", to the application queue.
	*/
	public void post(int eventId, Object payloadObj) {

			natSelfPost(eventId, payloadObj);
	}

	/* ******* Native method ******* */
	
	private static native void natSelfPost(int eventId, Object payloadObj);

}

