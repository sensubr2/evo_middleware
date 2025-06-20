/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigFilter.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigFilter</code> interface used to hold the RCU Config filter
 * information
 * </p>
 */
public interface RCUConfigFilter {

	/**
	 * Method to get the brand list type set with this object.
	 * 
	 * @return brandListType can be any of the following. <br>
	 *         {@link RCUConfigManager#BRAND_LIST_TYPE_POPULAR} or
	 *         {@link RCUConfigManager#BRAND_LIST_TYPE_OTHER}
	 */
	public int getBrandListType();

	/**
	 * Method to get the request offset set with this object.
	 * 
	 * @return start offset sets with this object.
	 */
	public int getRequestStartOffset();

	/**
	 * Method to get the request count set with this object.
	 * 
	 * @return numResult sets with this object.
	 */
	public int getRequestCount();

	/**
	 * Method to set the filter string set with this object.
	 * 
	 * @return filter string sets with this object.
	 */
	public String getFilterString();

	/**
	 * Method to set the brandListType to be filtered.
	 * 
	 * @param brandListType
	 *            can be any of the following. <br>
	 *            {@link RCUConfigManager#BRAND_LIST_TYPE_POPULAR} or
	 *            {@link RCUConfigManager#BRAND_LIST_TYPE_OTHER}
	 * 
	 * @throws IllegalArgumentException
	 *             when brandListType other then
	 *             {@link RCUConfigManager#BRAND_LIST_TYPE_POPULAR} or
	 *             {@link RCUConfigManager#BRAND_LIST_TYPE_OTHER}
	 * 
	 */
	public void setBrandListType(int brandListType);

	/**
	 * Method to set the request offset.
	 * 
	 * @param offset
	 *            to be set with this object.
	 * 
	 * @throws IllegalArgumentException
	 *             when offset passed less than zero.
	 */
	public void setRequestStartOffset(int offset);

	/**
	 * Method to set the number of result required.
	 * 
	 * @param numResult
	 *            required.
	 * 
	 * @throws IllegalArgumentException
	 *             when numResult passed less than or equal to zero.
	 */
	public void setRequestCount(int numResult);

	/**
	 * Method to set the filter string to filter the result.
	 * 
	 * @param filterString
	 *            to be set with this object.
	 * 
	 * @throws IllegalArgumentException
	 *             when filterString passed null
	 */
	public void setFilterString(String filterString);
}
