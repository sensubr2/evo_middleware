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
 *  File Name           :  GroupInfoImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.appbase.Locator;
import com.nds.core.epg.appbase.ContentUtilImpl;
import com.nds.epg.metadata.GroupInfo;

public class GroupInfoImpl implements GroupInfo {

	private String contentIdentifier;
	private String episodeTitle;
	private long seriesId;
	private long seasonNumber;
	private long episodeNumber;
	private long numOfMembers;
	private int groupType;

	/*
	 * Default constructor
	 */
	protected GroupInfoImpl() {
		episodeTitle = null;
		contentIdentifier = null;
		seriesId = 0;
		groupType = 0;
		seasonNumber = 0;
		episodeNumber = 0;
		numOfMembers = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.GroupInfo#getGroupId()
	 */
	public long getId() {
		return this.seriesId;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.GroupInfo#getGroupType()
	 */
	public int getType() {
		return this.groupType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.GroupInfo#getEpisodeTitle()
	 */
	public String getEpisodeTitle() {
		return this.episodeTitle;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.GroupInfo#getSeasonNumber()
	 */
	public long getSeasonNumber() {
		return this.seasonNumber;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.GroupInfo#getEpisodeNumber()
	 */
	public long getEpisodeNumber() {
		return this.episodeNumber;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.GroupInfo#getNumOfMembers()
	 */
	public long getMemberCount() {
		return this.numOfMembers;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.GroupInfo#getParentLocator()
	 */
	public Locator getParentLocator() {
		return ContentUtilImpl.getLocator(this.contentIdentifier);
	}
}
//[FEATURE_RICH_METADATA_END]//
