//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  BaseOfferImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.BaseOffer;

public class BaseOfferImpl implements BaseOffer {

	private String offerDescription;
	private long selfHandle;
	private long offerId;
	private long startTime;
	private long expiryTime;
	private long plannerRetention;

	/*
	 * Default constructor
	 */
	protected BaseOfferImpl() {
		offerDescription = null;
		selfHandle = 0;
		offerId = 0;
		startTime = 0;
		expiryTime = 0;
		plannerRetention = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.BaseOffer#getOfferId()
	 */
	public long getOfferId() {
		return this.offerId;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.BaseOffer#getStartDateTime()
	 */
	public long getStartDateTime() {
		return this.startTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.BaseOffer#getExpiryDateTime()
	 */
	public long getExpiryDateTime() {
		return this.expiryTime;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.BaseOffer#getPlannerRetention()
	 */
	public long getPlannerRetention() {
		return this.plannerRetention;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.BaseOffer#getDescription()
	 */
	public String getDescription() {
		return this.offerDescription;
	}
}
//[FEATURE_RICH_METADATA_END]//
