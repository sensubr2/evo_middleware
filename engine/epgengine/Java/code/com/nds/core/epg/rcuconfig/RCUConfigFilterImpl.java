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
 *  File Name           :  RCUConfigFilterImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.RCUConfigFilter;
import com.nds.epg.rcuconfig.RCUConfigManager;

/**
 * <p>
 * <code>RCUConfigFilterImpl</code> class for implementation of the
 * <code>RCUConfigFilter</code> interface which was used to hold the RCU config
 * filter related information
 * </p>
 */
public class RCUConfigFilterImpl implements RCUConfigFilter {

	private String filterString;
	private int brandListType;
	private int startOffset;
	private int count;

	protected RCUConfigFilterImpl() {
		this.filterString = null;
		this.brandListType = RCUConfigManager.BRAND_LIST_TYPE_INVALID;
		this.startOffset = 0;
		this.count = 0;
	}

	public int getBrandListType() {
		return this.brandListType;
	}

	public int getRequestStartOffset() {
		return this.startOffset;
	}

	public int getRequestCount() {
		return this.count;
	}

	public String getFilterString() {
		return this.filterString;
	}

	public void setBrandListType(int brandListType) {
		if ((brandListType != RCUConfigManager.BRAND_LIST_TYPE_POPULAR)
				&& (brandListType != RCUConfigManager.BRAND_LIST_TYPE_OTHER)) {
			throw new IllegalArgumentException();
		}
		this.brandListType = brandListType;
	}

	public void setRequestStartOffset(int offset) {
		if (offset >= 0) {
			this.startOffset = offset;
		} else {
			throw new IllegalArgumentException();
		}
	}

	public void setRequestCount(int numResult) {
		if (numResult > 0) {
			this.count = numResult;
		} else {
			throw new IllegalArgumentException();
		}
	}

	public void setFilterString(String filterString) {
		if (filterString == null || filterString.length() == 0) {
			throw new IllegalArgumentException();
		}
		this.filterString = filterString;
	}
}
