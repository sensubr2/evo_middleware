/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             	*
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
 *  File Name           :  CustomServiceImpl.java                   				*
 *  Author              :  Roshini Hegde                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface provides information of the Data Service.  *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.core.epg.system;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.CustomService;

/**
 * 
 * Class which allows Customisation of a service.
 *
 */
public class CustomServiceImpl implements CustomService {

	private int servIdentifier = 0;

	private int purpose = 0;

	private int type = 0;

	public CustomServiceImpl() {
		this.servIdentifier = 0;
		this.purpose = CustomService.PURPOSE_ILLEGAL;
		this.type = 0;
	}


	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.system.CustomService#setServiceIdentifier(int, byte)
	 */
	public void setServiceIdentifier(final int svcIdentifier, final byte type) {
		if ((type < CustomService.IDENTIFIER_TYPE_SERVICE_ID)
				|| (type > CustomService.IDENTIFIER_TYPE_PSEUDO_CH_NUM)) {
			throw new IllegalArgumentException();
		}
		if ((type == CustomService.IDENTIFIER_TYPE_SERVICE_ID)
				&& (svcIdentifier <= 0)) {
			throw new IllegalArgumentException();
		}

		if ((type == CustomService.IDENTIFIER_TYPE_PSEUDO_CH_NUM)
				&& (svcIdentifier < 0)) {
			throw new IllegalArgumentException();
		}
		this.servIdentifier = svcIdentifier;
		this.type = type;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.system.CustomService#getServiceIdentifier()
	 */
	public int getServiceIdentifier() {
		return this.servIdentifier;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.system.CustomService#getLocator()
	 */
	public Locator getLocator() throws InvalidLocatorException {
		final Locator loc = new DVBServiceLocatorImpl();

		if ((this.servIdentifier == 0) && (this.type == CustomService.IDENTIFIER_TYPE_SERVICE_ID)){
			throw new InvalidLocatorException(0);
		}
		if (natGetLocator(this.servIdentifier, this.type, loc) != JNI.OK) {
			throw new InvalidLocatorException(0);
		}
		return loc;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.system.CustomService#getPurpose()
	 */
	public int getPurpose() {
		return this.purpose;
	}

	/**********************Native Functions************************/
	private static native int natGetLocator(int servIdentifier, int type, Locator loc);

}
