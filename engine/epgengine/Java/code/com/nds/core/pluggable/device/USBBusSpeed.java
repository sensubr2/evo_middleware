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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  BusSpeed.java	     	        					*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Bus Speed. 				                   			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>USBBusSpeed</code> Interface gives the information about USB speed.
 * </p>
 */
public interface USBBusSpeed {
	/**
	 * Constants for USB bus speed low.
	 */
	public static final byte LOW = 0;

	/**
	 * Constants for USB bus speed full.
	 */
	public static final byte FULL = 1;

	/**
	 * Constants for USB bus speed high.
	 */
	public static final byte HIGH = 2;

}
