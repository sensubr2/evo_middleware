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
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  ExtendedServerInfoList.java                     		*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with server info from config doc	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.ip;

import com.nds.core.util.ListIterator;

/**
 * <P>
 * Interface provides the iterator for the different server information like SI,
 * CA, software download etc.
 * </P>
 * <P>
 * The application shall query through IPProvisionInfo.getExtendedServerInfoList
 * to retrieve the list of ExtendedServerInfo (e.g. ExtendedServerInfoList).The
 * application should listen to ConfigFileStatusListener callback before
 * trying retrieving this object. The event is triggered when the config file
 * has been acquired from the local DHCP server.
 * </P>
 */
public interface ExtendedServerInfoList extends ListIterator {

}
