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
*  File Name           	:  SelfPostCAEvents.java                                  					    *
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


public class SelfPostCAEvents{

	/*
	 * Droid self post event id start offset for CA OSDs
	 */
	public static final int SELF_POST_CA_START_OFFSET 								= SelfEventPoster.SELF_POST_EVENT_START_OFFSET;

	public static final int SELF_POST_CA_CLEAR				 						= SELF_POST_CA_START_OFFSET  + 1;
	
	public static final int SELF_POST_CA_INSERT_CARD 								= SELF_POST_CA_START_OFFSET  + 2;
	
	public static final int SELF_POST_CA_CARD_INVALID 								= SELF_POST_CA_START_OFFSET  + 3;

	public static final int SELF_POST_CA_SERVICE_BLOCKED 							= SELF_POST_CA_START_OFFSET  + 4;

	public static final int SELF_POST_CA_INVALID_VIEWING_CA_PACKET 				= SELF_POST_CA_START_OFFSET  + 5;

	public static final int SELF_POST_CA_CARD_NOT_AUTHORISED 						= SELF_POST_CA_START_OFFSET  + 6;

	public static final int SELF_POST_CA_HARDWARE_FAILURE 							= SELF_POST_CA_START_OFFSET  + 7;

	public static final int SELF_POST_CA_VIEWING_NOT_ALLOWED 						= SELF_POST_CA_START_OFFSET  + 8;

	public static final int SELF_POST_CA_SERVICE_BLACKED_OUT 						= SELF_POST_CA_START_OFFSET  + 9;

	public static final int SELF_POST_CA_SERVICE_EXPIRED	 						= SELF_POST_CA_START_OFFSET  + 10;

	public static final int SELF_POST_CA_SECURITY_PROBLEM	 						= SELF_POST_CA_START_OFFSET  + 11;

	public static final int SELF_POST_CA_NO_ACCOUNT_SLOTS	 						= SELF_POST_CA_START_OFFSET  + 12;

	public static final int SELF_POST_CA_INSUFFICIENT_CREDIT 						= SELF_POST_CA_START_OFFSET  + 13;

	public static final int SELF_POST_CA_WRONG_VIEWING_CARD 						= SELF_POST_CA_START_OFFSET  + 14;

	public static final int SELF_POST_CA_NO_CALLBACK_ABILITY 						= SELF_POST_CA_START_OFFSET  + 15;

	public static final int SELF_POST_CA_USE_NEW_CARD		 						= SELF_POST_CA_START_OFFSET  + 16;

	public static final int SELF_POST_CA_END_OF_PURCHASE_WINDOW					= SELF_POST_CA_START_OFFSET  + 17;

	public static final int SELF_POST_CA_NO_PPV_CAPABILITY	 						= SELF_POST_CA_START_OFFSET  + 18;

	public static final int SELF_POST_CA_STANDARD_OSD_19	 						= SELF_POST_CA_START_OFFSET  + 19;

	public static final int SELF_POST_CA_STANDARD_OSD_20	 						= SELF_POST_CA_START_OFFSET  + 20;

	public static final int SELF_POST_CA_BAD_IPPV_PACKET	 						= SELF_POST_CA_START_OFFSET  + 21;

	public static final int SELF_POST_CA_SPECIAL				 						= SELF_POST_CA_START_OFFSET  + 22;

	public static final int SELF_POST_CA_STANDARD_OSD_23	 						= SELF_POST_CA_START_OFFSET  + 23;

	public static final int SELF_POST_CA_STANDARD_OSD_24	 						= SELF_POST_CA_START_OFFSET  + 24;

	public static final int SELF_POST_CA_WRONG_CARD_TYPE	 						= SELF_POST_CA_START_OFFSET  + 25;

	public static final int SELF_POST_CA_CHAINING_IN_PROGRESS 						= SELF_POST_CA_START_OFFSET  + 26;

	public static final int SELF_POST_CA_STANDARD_OSD_27	 						= SELF_POST_CA_START_OFFSET  + 27;

	public static final int SELF_POST_CA_CARD_INITIALISING	 						= SELF_POST_CA_START_OFFSET  + 28;

	public static final int SELF_POST_CA_WAITING_FOR_APROVAL 						= SELF_POST_CA_START_OFFSET  + 29;

	public static final int SELF_POST_CA_TPPV_NOT_AUTHORISED 						= SELF_POST_CA_START_OFFSET  + 30;

	public static final int SELF_POST_CA_HDCP				 						= SELF_POST_CA_START_OFFSET  + 31;

	public static final int SELF_POST_CA_NO_MASTER_STB_AUTH 						= SELF_POST_CA_START_OFFSET  + 32;

	public static final int SELF_POST_CA_MASTER_STB_NOT_DEFINED					= SELF_POST_CA_START_OFFSET  + 33;

	public static final int SELF_POST_CA_PARENTAL_RATING_EXCEEDED					= SELF_POST_CA_START_OFFSET  + 34;

	public static final int SELF_POST_CA_SPENDING_LIMIT_EXCEEDED					= SELF_POST_CA_START_OFFSET  + 35;

	public static final int SELF_POST_CA_CHANNEL_BLOCKED	 						= SELF_POST_CA_START_OFFSET  + 36;

	public static final int SELF_POST_CA_OFFER_PPV			 						= SELF_POST_CA_START_OFFSET  + 37;

	public static final int SELF_POST_CA_OFFER_FREE_PREVIEW 						= SELF_POST_CA_START_OFFSET  + 38;

	public static final int SELF_POST_CA_OFFER_ISU			 						= SELF_POST_CA_START_OFFSET  + 39;

	public static final int SELF_POST_CA_NO_PURCHASE_INFO	 						= SELF_POST_CA_START_OFFSET  + 40;

	public static final int SELF_POST_CA_CARD_CHAIN_INITIATING						= SELF_POST_CA_START_OFFSET  + 41;

	public static final int SELF_POST_CA_CARD_CHAIN_ONE_MOMENT					= SELF_POST_CA_START_OFFSET  + 42;

	public static final int SELF_POST_CA_CARD_CHAIN_NEED_NEW_CARD				= SELF_POST_CA_START_OFFSET  + 43;

	public static final int SELF_POST_CA_CARD_CHAIN_NEED_OLD_CARD				= SELF_POST_CA_START_OFFSET  + 44;

	public static final int SELF_POST_CA_CARD_CHAIN_WRONG_CARD_NEED_NEW		= SELF_POST_CA_START_OFFSET  + 45;

	public static final int SELF_POST_CA_CARD_CHAIN_WRONG_CARD_NEED_OLD		= SELF_POST_CA_START_OFFSET  + 46;

	public static final int SELF_POST_CA_CARD_CHAIN_FAILED	 						= SELF_POST_CA_START_OFFSET  + 47;

	public static final int SELF_POST_CA_CARD_CHAIN_COMPLETED						= SELF_POST_CA_START_OFFSET  + 48;

	public static final int SELF_POST_CA_OVER_AIR_OSD		 						= SELF_POST_CA_START_OFFSET  + 49;

	public static final int SELF_POST_CA_CA_UNKNOWN		 						= SELF_POST_CA_START_OFFSET  + 50;

	public static final int SELF_POST_CA_CLEAR_PURCHASE_STATUS	 				= SELF_POST_CA_START_OFFSET  + 61;

	public static final int SELF_POST_CA_XTV_SUBSCRIPTION_BIT_MODIFIED  			= SELF_POST_CA_START_OFFSET  + 62; 

	public static final int SELF_POST_CA_PERSONAL_BIT_MODIFIED    					= SELF_POST_CA_START_OFFSET  + 63;


}

