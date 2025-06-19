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


public class SelfSoftwaredownloadEvent{
	/*
	 * Droid self post event id start offset for CA OSDs
	 */
	public static final int SELF_POST_SW_DWLD_START_OFFSET      = SelfPostCAEvents.SELF_POST_CA_CA_UNKNOWN;

	public static final int SELF_POST_SW_DWLD_FORCED_DOWNLODAD_1  = SELF_POST_SW_DWLD_START_OFFSET  + 1;
    
    public static final int SELF_POST_SW_DWLD_FORCED_DOWNLODAD_2  = SELF_POST_SW_DWLD_START_OFFSET  + 2;

    public static final int SELF_POST_SW_DWLD_NORMAL_DOWNLODAD_1  = SELF_POST_SW_DWLD_START_OFFSET  + 3;

    public static final int SELF_POST_SW_DWLD_NORMAL_DOWNLODAD_2  = SELF_POST_SW_DWLD_START_OFFSET  + 4;
}


