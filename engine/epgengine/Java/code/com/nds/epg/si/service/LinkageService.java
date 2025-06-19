/* ******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  LinkageService.java     								*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with linkage service.           	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.service;

import com.nds.epg.appbase.Locator;

/**
 * <p>
 * <code>LikageService</code> interface class which has the essential methods
 * for linakage Service.
 * </p>
 * Example of linkage service:
 * <p>
 * For Some cable VOD project, VOD transport streams are identified in the NIT
 * with fake TS_ID above 65500. Their original network ID is the fixed. [e.g.KBW
 * network ID (0xA018)]. VOD Transport stream information will be coded in NIT
 * with the fixed linkage type(e.g. for KBW linkage type is 0xA6) in the linkage
 * descriptors of NIT. Service group mask will also be specified in the same
 * descriptor.Application will be requesting for the list of descriptors with
 * the linkage type of 0xA6 using SIManager#getLinkageServices. Middleware will
 * be returning the list of Linakage services that contains service locator and
 * private data (i.e. Descriptor data) for the requested linkage type. This
 * information can be used by application to initiate Service Group Discovery.
 * </p>
 */
public interface LinkageService {
	/**
	 * Method is used to get the locator of the linkage service.
	 * 
	 * @return locator of the service.
	 * @see {@link com.nds.epg.si.service#DVBServiceLocator}
	 */
	public Locator getLocator();

	/**
	 * Method is used to get the service descriptor data byte array.This data
	 * can be used for various purpose by application.
	 * 
	 * @return The service descriptor data byte array.
	 */
	public byte[] getDescriptorData();

}