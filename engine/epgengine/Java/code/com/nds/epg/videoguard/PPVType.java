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
 *  File Name           :  PPVType.java	              							*
 *  Author              :  Anoop Samar                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with XtvSI module	       			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date: 										*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

/**
 * Interface provides information on the various kind of Pay Per View models.
 * 
 */

public interface PPVType {
	/**
	 * PPV Type is none.
	 */
	public static final int NONE = 0;

	/**
	 * PPV Type is Impulse Pay Per View.
	 */
	public static final int IPPV = 1;

	/**
	 * PPV Type is Order Pay Per View.
	 */
	public static final int OPPV = 2;

	/**
	 * PPV Type is Multiple Impulse PPV.
	 */
	public static final int MIPPV = 3;

	/**
	 * PPV Type is Multiple Order PPV.
	 */
	public static final int MOPPV = 4;

	/**
	 * PPV Type is Token Pay Per View.
	 */
	public static final int TPPV = 5;
}
