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
 *  File Name           :  BaseContentImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.core.epg.appbase.ContentUtilImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.GroupInfo;

public class BaseContentImpl implements BaseContent {

	private GroupInfo groupInfo;
	private String contentIdentifier;
	private String productionLocation;
	private String contentTitle;
	private String serviceId;
	private byte[] userNibble;
	private long selfHandle;
	private long contentDuration;
	private long startTime;
	private long endAvailibility;
	private int baseContentType;
	private int sourceType;
	private int parentalRating;
	private int starRating;
	private int audioType;
	private int aspectRatio;
	private int videoFormat;
	private int productionYear;
	private int eventId;
	private boolean catchup;
	private boolean adult;

	/*
	 * Default constructor
	 */
	protected BaseContentImpl() {
		groupInfo = new GroupInfoImpl();
		contentIdentifier = null;
		productionLocation = null;
		contentTitle = null;
		serviceId = null;
		baseContentType = 0;
		sourceType = 0;
		parentalRating = 0;
		userNibble = null;
		contentDuration = 0;
		selfHandle = 0;
		startTime = 0;
		starRating = 0;
		audioType = 0;
		aspectRatio = 0;
		videoFormat = 0;
		endAvailibility = 0;
		productionYear = 0;
		eventId = 0;
		catchup = false;
		adult = false;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getType()
	 */
	public int getType() {
		return this.baseContentType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#isAdult()
	 */
	public boolean isAdult() {
		return this.adult;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getSource()
	 */
	public int getSource() {
		return this.sourceType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getParentalRating()
	 */
	public int getParentalRating() {
		return this.parentalRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getTitle()
	 */
	public String getTitle() {
		return this.contentTitle;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getUserNibbles()
	 */
	public byte[] getUserNibbles() {
		return this.userNibble;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getService()
	 */
	public String getService() {
		return this.serviceId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getDuration()
	 */
	public long getDuration() {
		return this.contentDuration;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getStartTime()
	 */
	public long getStartTime() {
		return this.startTime;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getStarRating()
	 */
	public int getStarRating() {
		return this.starRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getAudioType()
	 */
	public int getAudioType() {
		return this.audioType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getAspectRatio()
	 */
	public int getAspectRatio() {
		return this.aspectRatio;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getVideoFormat()
	 */
	public int getVideoFormat() {
		return this.videoFormat;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getEndAvailibility()
	 */
	public long getEndAvailibility() {
		return this.endAvailibility;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getProductionYear()
	 */
	public int getProductionYear() {
		return this.productionYear;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getProductionLocation()
	 */
	public String getProductionLocation() {
		return this.productionLocation;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#isCatchup()
	 */
	public boolean isCatchup() {
		return this.catchup;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getGroupInfo()
	 */
	public GroupInfo getGroupInfo() {
		return this.groupInfo;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getEventId()
	 */
	public int getEventId() {
		return this.eventId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.BaseContent#getLocator()
	 */
	public Locator getLocator() {
		return ContentUtilImpl.getLocator(this.contentIdentifier);
	}
}
//[FEATURE_RICH_METADATA_END]//
