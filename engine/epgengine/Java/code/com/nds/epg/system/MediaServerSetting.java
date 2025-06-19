/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems             	            *
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  MediaServerSetting.java 			   				    *
 *  Author              :  Harish Bhat	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows EPG to get and set Media server settings      *
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * The <code>MediaServerSetting</code> is a interface that is the central point
 * for setting/retrieving server type, UDN, and friendly name. It provides with
 * an interface to get and set the Objects from/to the persistent store.
 * 
 */
public interface MediaServerSetting {

	/**
	 * Set the Media server type to local cache. <br>
	 * 
	 * @see MediaServerType
	 * @param type
	 *            Server type
	 */
	public void setMediaServerType(int type);

	/**
	 * Set the Universal Device Name of UPNP device to local cache. <br>
	 * 
	 * @param udn
	 *            Universal Device Name String
	 * 
	 */
	public void setUDN(String udn);

	/**
	 * Set the friendly name property of UPNP device to local cache. <br>
	 * 
	 * @param friendlyName
	 *            device friendly name String
	 * 
	 */

	public void setFriendlyName(String friendlyName);

	/**
	 * Provides application to get the media server type.
	 * 
	 * @return media server type. Type can be
	 *         {@link MediaServerType#MEDIAGATEWAY_SERVER},
	 *         {@link MediaServerType#MRDVR_SERVER}
	 * 
	 */
	public int getMediaServerType();

	/**
	 * Method returns String property holding the Universal Device Name of the
	 * device.
	 * 
	 * @return String that indicates UDN of the device.
	 */

	public String getUDN();

	/**
	 * Method returns Friendly Name of the server.
	 * 
	 * @return String that indicates the Friendly Name.
	 */

	public String getfriendlyName();
}
