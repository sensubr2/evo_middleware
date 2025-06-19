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
 *  Task/Module Name    :  com.nds.epg.si									    *
 *  File Name           :  UpdateQueryType.java                                	*
 *  Author              :  Kunalk                                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  This interface is provides the constant to find       *
 *                      :  out any change regarding of SI tables or descriptor  *
 *                         in the table                                         *
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.si;

/*
 * <p>
 * <code>UpdateQueryType </code> This interface is provides the constant to find
 * <br> out any change regarding of SI tables.
 * </p>
 *
 * @see SIManager#getUpdateStatus(int type)
 * @see SIManager#resetUpdateStatus(int type)
 */

public interface UpdateQueryType {

	/**
	 * @deprecated replaced by {@link #BROADCASTER_SERVICE_LIST}
	 * <p>
	 *  Currently Broadcaster service list is always created from
	 *  BAT. Now onwards, it will depend on client configuration switch,
	 *  source could be either BAT or NIT. So BROADCASTER_SERVICE_LIST is
	 *  way for forward. So the use of BAT_SERVICE_LIST should be
	 *  discouraged.
	 *  </p>
	 * This constant specifies change in service in BAT
	 */
	public static final int BAT_SERVICE_LIST = 0x0001;

	/**
	 * This constant specifies the change in the NIT table version for MFN scan.
	 * This constant has to be used only for query using method
	 * getUpdateStatus() and should not be used with resetUpdateStatus() which
	 * will throw InvalidParamenterException for this constant
	 */
	public static final int NIT_VERSION_CHANGE_FOR_MFN_SCAN = 0x0002;

	/**
	 * This constant specifies change in Broadcaster service. Broadcaster
	 * service can be created either from BAT or NIT.
	 */

	public static final int BROADCASTER_SERVICE_LIST = 0x0003;
}
