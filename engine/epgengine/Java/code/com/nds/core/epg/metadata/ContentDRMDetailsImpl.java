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
 *  File Name           :  ContentDRMDetailsImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.ContentDRMDetails;
import com.nds.epg.metadata.DRMDetails;

public class ContentDRMDetailsImpl implements ContentDRMDetails {

	private DRMDetails drmDetails;
	private long offerEndDateTime;
	
	/*
	 * Default constructor
	 */
	protected ContentDRMDetailsImpl() {
		this.drmDetails = new DRMDetailsImpl();
		this.offerEndDateTime = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDRMDetails#getDRMDetails()
	 */
	public DRMDetails getDRMDetails() {
		return this.drmDetails;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.ContentDRMDetails#getOfferEndDateTime()
	 */
	public long getOfferEndDateTime() {
		return this.offerEndDateTime;
	}
}
//[FEATURE_RICH_METADATA_END]//
