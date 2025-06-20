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
 *  File Name           :  ModemLineStatusConstants.java    								*
 *  Author              :  Venkata G	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get the information about the	*
 *						   states of the modem line									        *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * ModemLineStatusConstants contains the various states of the modem line 
 */
public interface ModemLineStatusConstants {

	/* Modem Line State -- Ring Termination */
    public static final int  MODEM_RING_TERMINATION      = 0;

    	/* Modem Line State -- Imcoming Ringing */
    public static final int MODEM_INCOMING_RINGING     = 1;
    	
    	/* Modem Line State -- On Hook */
    public static final int  MODEM_LINE_ON_HOOK          	= 2;

    	/* Modem Line State -- Off Hook */
    public static final int MODEM_LINE_OFF_HOOK         	= 3;
  
}

