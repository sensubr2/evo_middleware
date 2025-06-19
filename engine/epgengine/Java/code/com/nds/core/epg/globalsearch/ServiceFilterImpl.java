/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  ServiceFilterImpl.java
 *  Author              :  Ramarao
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.globalsearch;

import com.nds.epg.globalsearch.ServiceFilter;
import com.nds.epg.globalsearch.ServiceFilterConstants;

public class ServiceFilterImpl extends ServiceFilter{

	long serviceTypeMask;
	boolean negate;

	public ServiceFilterImpl() {
		this.serviceTypeMask = ServiceFilterConstants.SVC_TYPE_UNKNOWN_MASK;
		this.negate = false;
	}
	
	public ServiceFilterImpl(final ServiceFilterImpl serviceFilter) {
		this.serviceTypeMask = serviceFilter.serviceTypeMask;
		this.negate = serviceFilter.negate;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.ServiceFilter#setServiceTypeMask(long,boolean)
	 */
	public void setServiceTypeMask(final long dvbServiceTypeMask,final boolean negateValue) {
		this.serviceTypeMask = dvbServiceTypeMask;
		this.negate = negateValue;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.ServiceFilter#getServiceTypeMask()
	 */
	public long getServiceTypeMask() {
		return this.serviceTypeMask;
	}
    /*
	 * (non-Javadoc)
	 * @see com.nds.epg.globalsearch.ServiceFilter#isNegateOfServicetypeMask()
	 */
	public boolean isNegateOfServicetypeMask() {
		return this.negate;
	}
}
