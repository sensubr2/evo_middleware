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
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  ServiceFilter.java
 *  Author              :  Ramarao
 *  Originated          :
 *
 ******************************************************************************/
 
package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.ServiceFilterImpl;

/**
 * <code>ServiceFilter</code> provides an interface to the application to set a
 * combination of service specific filters when searching for specific content.<br>
 * 
 * 
 * @see GlobalSearchFilter
 */
public abstract class ServiceFilter {

	/**
	 * protected constructor with default values.
	 */
	protected ServiceFilter(){
		/* Default constructor */
	}
	
	/**
	 * Method to get the <code>ServiceFilter</code> object with default values.
	 * 
	 * @return <code>ServiceFilter</code> object.
	 * 
	 */
	public static ServiceFilter getServiceFilter(){
		return new ServiceFilterImpl();
	}
	
	/**
	 * Sets the DVB Service Type mask for filter.
	 * 
	 * @param dvbServiceTypeMask
	 *            Service Filter Mask to set
	 *        negateVlaue
	 *        	  Negate value to set
	 * 
	 * @throws IllegalArgumentException
	 *             if the Service Filter Mask passed is invalid
	 *             
	 * @see SearchFilterMask
	 */
	 public abstract void setServiceTypeMask(final long dvbServiceTypeMask, final boolean negateVlaue);
	
	/**
	 * Get the current DVB Service Type mask for filter.
	 *
	 * @return the service type mask value.
	 */
	public abstract long getServiceTypeMask();
	
    /**
	 * Get the current DVB Service Type mask negate value.
	 *
	 * @return the service type mask negate value.
	 */
	 public abstract boolean isNegateOfServicetypeMask();

	 
}
