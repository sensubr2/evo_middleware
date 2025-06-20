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
 *  Task/Module Name    :  com.nds.core.epg.xtvsi       						*
 *  File Name           :  AssetInfoImpl.java									*
 *  Author              :  Abhoy Goyal				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  		                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.xtvsi;

import com.nds.epg.xtvsi.AssetInfo;

/**
 * <code>AssetInfoImpl</code> provides interface to application for getting the
 * extra information related to <code>IPEvent</code>.
 * 
 * <p>
 * The extra information could be the rank, star rating, group type or info
 * bits.
 * </p>
 * 
 */
public class AssetInfoImpl implements AssetInfo {

	/*
	 * EPG info Bits.
	 */
	private byte[] epgInfoBits;

	/*
	 * Rank
	 */
	private int rank;
	
	/*
	 * End Time
	 */
	private int endTime;

	/*
	 * Group Type
	 */
	private int groupType;

	/**
	 * constructor
	 */
	protected AssetInfoImpl() {
		this.endTime = 0;
		this.epgInfoBits = null;
		this.groupType = 0;
		this.rank = 0;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.xtvsi.AssetInfo#getRank()
	 */
	public int getRank() {
		return this.rank;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.xtvsi.AssetInfo#getEndTime()
	 */
	public int getEndTime() {
		return this.endTime;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.xtvsi.AssetInfo#getGroupType()
	 */
	public int getGroupType() {
		return this.groupType;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.xtvsi.AssetInfo#getEPGInfoBits(int)
	 */
	public byte[] getEPGInfoBits(final int numBytes) throws IllegalArgumentException {
		if ((numBytes < 0) || (numBytes > 1)) {
			throw new IllegalArgumentException();
		}

		return this.epgInfoBits;
	}

}
