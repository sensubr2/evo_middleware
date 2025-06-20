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
 *  File Name           :  BusType.java	     	        						*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Bus Type Interface. 				                   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>BusType</code> Interface gives the information about Bus type.
 * </p>
 */

public interface BusType {

	/**
	 * Unknown Bus Type.
	 */
	public static final byte UNKNOWN = 0x00;

	/**
	 * USB Bus Type.
	 */
	public static final byte USB = 0x01;

	/**
	 * SATA Bus Type.
	 */
	public static final byte SATA = 0x02;

	/**
	 * ESATA Bus Type.
	 */
	public static final byte ESATA = 0x04;

	/**
	 * RGMII Bus Type.
	 */
	public static final byte RGMII = 0x08;

	/**
	 * Any or All Bus Type.
	 */
	public static final byte ANY = 0x7F;

}
