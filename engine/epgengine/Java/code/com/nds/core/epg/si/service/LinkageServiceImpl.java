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
 *  Task/Module Name    :  com.nds.core.epg.si.service							*
 *  File Name           :  LinkageServiceImpl.java             					*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI Linkage services. 	*
 *                      :                                                      	*
 ****************************************************************************** */
package com.nds.core.epg.si.service;

import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.LinkageService;

/*
 * <p> <code>LinkageServiceImpl</code> is the implementation class. </p> <p>
 * <code>LinkageServiceImpl</code> will implements the <code>LinkageService</code>
 * interface. </p>
 */

public class LinkageServiceImpl implements LinkageService {

	/* Linkage service locator */
	Locator loc = null;

	/* Linkage service descriptor data array */
	byte[] descrData = null;

	/**
	 * Default constructor
	 */

	public LinkageServiceImpl() {
		loc = new DVBServiceLocatorImpl();
	}

	public Locator getLocator() {
		return loc;
	}

	public byte[] getDescriptorData() {
		return descrData;
	}

}
