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
 *  File Name           :  CreditImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.Credit;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.RequestInfo;

public class CreditImpl implements Credit {

	private MetadataList mediaList;
	private String personTitle;
	private String personGivenName;
	private String personFamilyName;
	private String organisationName;
	private long selfHandle;
	private int creditType;

	/*
	 * Default constructor
	 */
	protected CreditImpl() {
		mediaList = null;
		personTitle = null;
		personGivenName = null;
		personFamilyName = null;
		organisationName = null;
		creditType = 0;
		selfHandle = 0;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Credit#getPersonTitle()
	 */
	public String getPersonTitle() {
		return this.personTitle;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Credit#getType()
	 */
	public int getType() {
		return this.creditType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Credit#getPersonGivenName()
	 */
	public String getPersonGivenName() {
		return this.personGivenName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Credit#getPersonFamilyName()
	 */
	public String getPersonFamilyName() {
		return this.personFamilyName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Credit#getOrganisationName()
	 */
	public String getOrganisationName() {
		return this.organisationName;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.Credit#getMediaList()
	 */
	public MetadataList getMediaList() throws MetadataException {
		if (this.mediaList == null) {
			// List is not created yet. Hence create it now.
			this.mediaList = new MetadataListImpl(
					MetadataPropertyType.PROPERTY_CREDIT_MEDIA_LIST,
					this.selfHandle, 0 /* Testing */, RequestInfo.CONTENT_DETAIL);
		}
		return this.mediaList;
	}
}
//[FEATURE_RICH_METADATA_END]//
