/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.si.metadata
 *  File Name           :  SIMetadataImpl.java
 *  Author              :  Ravikumara Siddappa
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.si.metadata;

import com.nds.epg.si.metadata.SIMetadata;

public class SIMetadataImpl implements SIMetadata {

	private Object siData;
	private int property;

	protected SIMetadataImpl() {
		/* Default Constructor */
	}

	protected void setMetadata(final Object metaData) {
		this.siData = metaData;
	}

	public int getPropertyType() {
		return this.property;
	}

	public Object getProperty() {

		return this.siData;
	}
}
