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
 *  File Name           :  OfferDRMDetailsImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.DRMDetails;
import com.nds.epg.metadata.OfferDRMDetails;

public class OfferDRMDetailsImpl implements OfferDRMDetails {

	private DRMDetails drmDetails;
	private boolean hasFECM;
	private boolean isBundle;

	/*
	 * Default constructor
	 */
	protected OfferDRMDetailsImpl() {
		this.drmDetails = new DRMDetailsImpl();
		this.hasFECM = false;
		this.isBundle = false;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.OfferDRMDetails#getDRMDetails()
	 */
	public DRMDetails getDRMDetails() {
		return this.drmDetails;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.OfferDRMDetails#hasFECM()
	 */
	public boolean hasFECM() {
		return this.hasFECM;
	}
	
	/* (non-Javadoc)
	 * @see com.nds.epg.metadata.OfferDRMDetails#isBundle()
	 */
	public boolean isBundle(){
		return this.isBundle;
	}	
}
//[FEATURE_RICH_METADATA_END]//
