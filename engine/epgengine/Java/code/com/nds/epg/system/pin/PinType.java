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
 *  Task/Module Name    :  com.nds.epg.system.pin								*
 *  File Name           :  PinType.java  	                   				*
 *  Author              :  Saravanan KR                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                                  						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.system.pin;

/**
 * This interface lists the various pin types that STB can support. The pins
 * supported for a project will be defined via client. This list is a super set
 * of all projects.
 */
public interface PinType {

	/**
	 * Pin Type - Card Pin
	 */
	public static final int CARD = 1;

	/**
	 * Pin Type - Auto Generated pin based on diagnostics (changing of pin is
	 * not supported)
	 */
	public static final int AUTO_GENERATED = 2;

	/**
	 * Pin Type - Pin 1 stored in EPG Engine NVRAM
	 * <br>
	 * Corresponds to client macro CLIENT_SECONDARY_PIN_CONTROL_ITEM_ORDER.
	 * This constant corresponds to index 1 of the above mentioned
	 * client macro 's array value.
	 */
	public static final int STB_1 = 3;

	/**
	 * Pin Type - Pin 2 stored in EPG Engine NVRAM
	 * <br>
	 * Corresponds to client macro CLIENT_SECONDARY_PIN_CONTROL_ITEM_ORDER.
	 * This constant corresponds to index 2 of the above mentioned
	 * client macro's array value.
	 */
	public static final int STB_2 = 4;

}
