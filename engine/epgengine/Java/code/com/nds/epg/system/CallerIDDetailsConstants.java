/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  CallerIDDetailsConstants.java    								*
 *  Author              :  Venkata G	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get the information about the	*
 *						   callerID flags									        *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * CallerIDDetailsConstants contains the info callerID flags
 */
public interface CallerIDDetailsConstants {


    public static final int  NO_FLAGS	= 0x0;


    public static final int CALLER_ID_NUMBER_PRIVATE_FLAG	= 0x1;
    	

    public static final int  CALLER_ID_NUMBER_OUT_OF_AREA_FLAG	= 0x2;


    public static final int CALLER_ID_NAME_PRIVATE_FLAG	= 0x4;


    public static final int  CALLER_ID_NAME_OUT_OF_AREA_FLAG	= 0x8;


    public static final int CALLER_ID_MSG_WAITING_FLAG	= 0x10;


    public static final int CALLER_ID_MSG_WAITING_ON_FLAG	= 0x20;
    
}

