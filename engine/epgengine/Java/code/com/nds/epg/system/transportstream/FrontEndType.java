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
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  FrontEndType.java     	                            *
 *  Author              :  Ravichandranr                             			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various FrontEndType 	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   	 $$Author:   	  $$Date:    	$ 							*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

/**
 * Class FrontEndType.
 * It provides different front end types as Cable, Satellite,IP,TERRESTRIAL.
 * <b>FrontEndType</b> acts as a data class for front end information.  
 */
public class FrontEndType {
	
	/** The Constant SATELLITE. */
	public final static byte SATELLITE=0;

	/** The Constant CABLE. */
	public final static byte CABLE=1;
	
	/** The Constant IP. */
	public final static byte IP=2;
	
	/** The Constant TERRESTRIAL. */
	public final static byte TERRESTRIAL=3;	
	
}

