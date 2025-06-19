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
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  FECMImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.FECM;

public class FECMImpl implements FECM {

	private byte[] fecmPayload;

	/*
	 * Default constructor
	 */
	protected FECMImpl() {
		fecmPayload = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.FECM#getPayload()
	 */
	public byte[] getPayload() {
		return this.fecmPayload;
	}
}
//[FEATURE_RICH_METADATA_END]//
