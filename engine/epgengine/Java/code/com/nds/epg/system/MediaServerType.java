/* ******************************************************************************
 *           Copyright (c) 2014       : Cisco Systems             	            *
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
 *  File Name           :  MediaServerType.java                   				*
 *  Author              :  Harish Bhat                                          *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows user to specify server types.   	            *
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * The <code>MediaServerType</code> is a interface that specifies the different
 * server types.
 * @see MediaServerSetting
 */

public interface MediaServerType {

	/**
	 * Constant to indicate that the server type is UnKnown.
	 */
	public static final int UNKNOWN_SERVER = 0;

	/**
	 * Constant to indicate that the server type is MRDVR.
	 */
	public static final int MEDIAGATEWAY_SERVER = 1;

	/**
	 * Constant to indicate that the server type is MediaGateway.
	 */
	public static final int MRDVR_SERVER = 2;

}
