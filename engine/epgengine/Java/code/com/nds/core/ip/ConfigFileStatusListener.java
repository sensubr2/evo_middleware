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
 *  Project Name        :  EPG Engine                                           *
 *  Task/Module Name    :  com.nds.core.ip								    	*
 *  File Name           :  ConfigFileStatusListener.java  					*
 *  Author              :  Dipanakr Dey                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with new config file acquire 		*
 *  					   notification	          								*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

/**
 * <br>
 * The interface <CODE>ConfigFileStatusListener</CODE> provices the
 * notification to application if the new config file has acquired.
 */
public interface ConfigFileStatusListener {
	/**
	 * Constant for new config file acquired
	 */
	public static final int NEW_CONFIG_FILE_ACQUIRED = 0;

	/**
	 * This notification method needs to be implemented by the application. If
	 * it has to receive the notification of new config file acquired,
	 * notification will be sent to Application. <br>
	 * As soon as application receives this callback they should update their
	 * provision information.
	 * 
	 * @param status -
	 *            integer denoting the type of OCT event notification.
	 */
	public void notifyStatus(int status);
}
