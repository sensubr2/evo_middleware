/** ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                             	*
 *  Project Name        			:  VMEngine                                 *
 *  Task/Module Name    		    :  com.nds.core.epg.si.event				*
 *  File Name           			:  IPEventImpl.java               			*
 *  Author              			:  Kirti Kitekar 			                *
 *  Originated          			:									        *
 *                                                                             	*
 *  Description         			:  Interface to deal with IP module	        *
 *                                  :			                              	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 1 2007 $ 				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import java.net.MalformedURLException;
import java.net.URL;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.content.ContentSourceType;
import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.AssetInfo;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.IPEventContentType;
import com.nds.epg.xtvsi.VideoFormatType;

/**
 * <p>
 * <code>IPEventImpl</code> is an implementation class .
 * </p>
 *
 * <p>
 * <code>IPEventImpl</code>Implements the <code>IPEvent</code>interface .
 * </p>
 */

public class IPEventImpl implements IPEvent {

	private static final int PRICE_CONVERSION_FACTOR = 100;

	/*
	 * ClassificationKeys.
	 * NOTE:
	 * Should not be access directly other than GlobalSearchResultListImpl.java file.
	 * Only getter is implemented to get the values of classificationKeys member.
	 */
	public String[] classificationKeys;

	/*
	 * Event Locator.
	 */
	private EventLocator evtLoc;

	/*
	 * IP Event category.
	 */
	private EventCategory evtCategory;

	/*
	 * Single Asset Info
	 */
	private AssetInfo assetInfo;

	/*
	 * Parent Locator
	 */
	private Locator parentLoc;

	/*
	 * Asset ID.
	 */
	private byte[] assetID;

	/*
	 * FECM.
	 */
	private byte[] fECM;

	/*
	 * Event private data.
	 */
	private byte[] eventPrivateData;

	/*
	 * IP Event name.
	 */
	private String evtName;

	/*
	 * IP Event offer name.
	 */
	private String offerTitle;

	/*
	 * IP Event Description.
	 */
	private String evtDescription;

	/*
	 * IP Event Url.
	 */
	private String evtUrl;

	/*
	 * OECM Files path. OECM files will be availble on CDN server.
	 */
	 private String oecmURL = null;

	/*
	 * Thumbnail URL associated with the event
	 */
	private String thumbnailURL;

	/*
	 * IP event extended info
	 */
	private String extEventInfo;

	/*
	 * Episode Title
	 */
	private String episodeTitle;

	/*
	 * currency Symbol
	 */
	private String currencySymbol;

	/*
	 * Price value converted in to string format.
	 */
	private String priceStr;

	/*
	 * CMDC content loctor. Populated during global search
	 */
	private String CMDCContentLocator;

	/*
	 * Bill board URL associated with the event
	 */
	private String billboardURL;

	/*
	  * IP Catchup Event start time.
	  */
	private long catchupEventStartTime;

	/*
	 * Exhibition date of the event.
	 */
	private long exhibitionTime;

	/*
	 * Event Program ID.
	 */
	private int evtProgID;

	/*
	 * Group Programme ID.
	 */
	private int groupProgID;

	/*
	 * IP Event Duration.
	 */
	private int evtDuration;

	/*
	 * Series ID.
	 */
	private int seriesID;
    
	/*
	 * Estimated Size.
	 */
	private int evtEstimatedSize;

	/*
	 * IP Event Content type.
	 */
	private int evtContentType;

	/*
	 * This field will indicate whether this event is series event or not.
	 * Values can only be JNI.TURE or JNI.FALSE
	 */
	private int evtIsSeries;

	/*
	 * IP Event Rating
	 */
	private int evtRating;

	/*
	 * IP Event Content.
	 */
	private int evtContent;

	/*
	 * IP Event Start Time.
	 */
	private int evtStartTime;

	/*
	 * IP Event Type.
	 */
	private int evtType;

	/*
	 * Event Catalog ID.
	 */
	private int evtCatID;

	/*
	 * Expected size in KB, used for disk conflict.
	 */
	private int evtDiskExpectedSize;

	/*
	 * IP Event Asset resolution Type [HD/SD/3D]
	 */
	private int eventResolutionType;

	/*
	 * IP Event User Nibble
	 */
	private int evtUserNibble;

	/*
	 * Price of the event, if the event is purchasable
	 */
	private int price;

	/*
	 * Star Rating
	 */
	private int starRating;

	/*
	 * Year of Release
	 */
	private int yearOfRelease;

	/*
	 * Source of this event.
	 */
	private int contentSourceType;

	/*
	 * Event Classification ID.
	 */
	private int evtClassificationID;

	/*
	 * Episode number.
	 */
	private int episodeNumber;

	/*
	 * Season number.
	 */
	private int seasonNumber;

	public static final boolean featureEnabled = true;

	public IPEventImpl(final int sourceType) {
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.evtCatID = 0;
		this.evtProgID = 0;
		this.groupProgID = 0;
		this.price = 0;
		this.thumbnailURL = null;
		this.episodeTitle = null;
		this.currencySymbol = null;
		this.offerTitle = null;
		this.priceStr = null;
		this.classificationKeys = new String[0];
		this.contentSourceType = sourceType;
		this.starRating = 0;
		this.assetInfo = new AssetInfoImpl();
		this.yearOfRelease = 0;
		this.evtLoc = new IPEventLocatorImpl();
		this.parentLoc = new LocatorImpl();
		this.catchupEventStartTime = 0;
		this.exhibitionTime = 0;
		this.evtClassificationID = 0;
		this.episodeNumber = 0;
		this.seasonNumber = 0;
		this.billboardURL = null;
	}

	public IPEventImpl(final int ipEventCatID, final int ipEventProgID) {
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.evtCatID = ipEventCatID;
		this.evtProgID = ipEventProgID;
		this.price = 0;
		this.thumbnailURL = null;
		this.episodeTitle = null;
		this.offerTitle = null;
		this.currencySymbol = null;
		this.priceStr = null;
		this.starRating = 0;
		this.yearOfRelease = 0;
		this.assetInfo = null;
		this.evtLoc = new IPEventLocatorImpl(ipEventCatID,ipEventProgID);
		this.catchupEventStartTime = 0;
		this.exhibitionTime = 0;
		this.evtClassificationID = 0;
		this.episodeNumber = 0;
		this.seasonNumber = 0;
	}

	public IPEventImpl(final int ipEventCatID, final int ipEventProgID, final int ipEventGroupID) {
		this.evtCategory = new DVBEventCategoryImpl(0, 0);
		this.evtCatID = ipEventCatID;
		this.evtProgID = ipEventProgID;
		this.groupProgID = ipEventGroupID;
		this.price = 0;
		this.thumbnailURL = null;
		this.episodeTitle = null;
		this.currencySymbol = null;
		this.offerTitle = null;
		this.priceStr = null;
		this.starRating = 0;
		this.yearOfRelease = 0;
		this.assetInfo = null;
		this.evtLoc = new IPEventLocatorImpl(ipEventCatID,ipEventProgID);
		this.catchupEventStartTime = 0;
		this.exhibitionTime = 0;
		this.evtClassificationID = 0;
		this.episodeNumber = 0;
		this.seasonNumber = 0;
		this.CMDCContentLocator = null;
	}

	public int getEventContentType() {
		return this.evtContentType;
	}

	public void setEventContentType(final int contentType)
			throws InvalidParameterException {
		switch (contentType) {
		case IPEventContentType.CONTENT_TYPE_MOVIE:
		case IPEventContentType.CONTENT_TYPE_TRAILERS:
		case IPEventContentType.CONTENT_TYPE_MARKETING_VIDEO:
		case IPEventContentType.CONTENT_TYPE_HELP_VIDEO:
			this.evtContentType = contentType;
			break;

		default:
			throw new InvalidParameterException(0, "Invalid Content Type");
		}
	}

	public String getEventURL() {
		return this.evtUrl;
	}

	public void setEventURL(final String url) throws InvalidParameterException {
		if (url == null) {
			throw new InvalidParameterException(0, "Invalid Url");
		}

		this.evtUrl = url;
	}

	public EventCategory getEventCategory() {
		return this.evtCategory;
	}

	public void setEventCategory(final EventCategory eventCategory)
			throws InvalidParameterException {
		if (eventCategory == null) {
			throw new InvalidParameterException(0, "Invalid Event Category");
		}

		this.evtCategory = eventCategory;
	}

	public int getEventRating() {
		return this.evtRating;
	}

	public void setEventRating(final int eventRating)
			throws InvalidParameterException {
		if (eventRating < 0) {
			throw new InvalidParameterException(0, "Invalid Event Rating");
		}
		this.evtRating = eventRating;
	}

	public int getEventContent() {
		return this.evtContent;
	}

	public int getEventUserNibble(final byte requiredNibble)
			throws InvalidParameterException {
		int ret = JNI.ERROR;

		if ((requiredNibble < 0) || (requiredNibble > SECOND_USER_NIBBLE)) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
		if (requiredNibble == FIRST_USER_NIBBLE) {
			ret = this.evtUserNibble & 0x0F;
		} else if (requiredNibble == SECOND_USER_NIBBLE) {
			ret = this.evtUserNibble & 0xF0;
		} else if (requiredNibble == BOTH_USER_NIBBLES) {
			ret = this.evtUserNibble;
		}
		return ret;
	}

	public void setEventContent(final int eventContent)
			throws InvalidParameterException {
		if (eventContent < 0) {
			throw new InvalidParameterException(0, "Invalid Event Content");
		}
		this.evtContent = eventContent;
	}

	public int getEventDuration() {
		return this.evtDuration;
	}

	public void setEventDuration(final int eventDuration)
			throws InvalidParameterException {
		if (eventDuration <= 0) {
			throw new InvalidParameterException(0, "Invalid Event Duration");
		}
		this.evtDuration = eventDuration;
	}

	public String getEventName() {
		return this.evtName;
	}

	public void setEventName(final String eventName) throws InvalidParameterException {
		if (eventName == null) {
			throw new InvalidParameterException(0, "Invalid Event Name");
		}
		this.evtName = eventName;
	}

	public String getEventDescription() {
		return this.evtDescription;
	}

	public void setEventDescription(final String eventDescription)
			throws InvalidParameterException {
		if (eventDescription == null) {
			throw new InvalidParameterException(0, "Invalid Event Description");
		}
		this.evtDescription = eventDescription;
	}

	public boolean isSeriesEvent() {
		return (this.evtIsSeries != 0);
	}

	public void setSeriesEvent(final boolean isSeries) {
		if (isSeries == true) {
			this.evtIsSeries = JNI.TRUE;
		} else {
			this.evtIsSeries = JNI.FALSE;
		}
	}

	public int getEventCatalogID() {
		return this.evtCatID;
	}

	public void setEventCatalogID(final int evtCatalogID)
			throws InvalidParameterException {
		if (evtCatalogID < 0) {
			throw new InvalidParameterException(0, "Invalid Event CatalogID");
		}
		((IPEventLocatorImpl)this.evtLoc).setCatalogId(evtCatalogID);
		this.evtCatID = evtCatalogID;
	}

	public int getEventProgramID() {
		return this.evtProgID;
	}

	public void setEventProgramID(final int evtProgramID)
			throws InvalidParameterException {
		if (evtProgramID < 0) {
			throw new InvalidParameterException(0, "Invalid Event ProgramID");
		}
		((IPEventLocatorImpl)this.evtLoc).setProgramId(evtProgramID);
		this.evtProgID = evtProgramID;
	}

	public int getGroupProgramID() {
		return this.groupProgID;
	}

	public void setGroupProgramID(final int groupProgrammeID)
			throws InvalidParameterException {
		if (groupProgrammeID < 0) {
			throw new InvalidParameterException(0, "Invalid Group ProgrammeID");
		}
		this.groupProgID = groupProgrammeID;
	}

	public byte[] getAssetID() {
		return assetID;
	}

	public void setAssetID(final byte[] assetID) throws InvalidParameterException {
		if (assetID == null || assetID.length == 0) {
			throw new InvalidParameterException(0,
					"Asset ID array cannot be null or empty");
		}
		this.assetID = assetID;
	}

	public byte[] getFECM() {
		return fECM;
	}

	public void setFECM(final byte[] fECM) throws InvalidParameterException {
		if (fECM == null || fECM.length == 0) {
			throw new InvalidParameterException(0,
					"FECM array cannot be null or empty");
		}
		this.fECM = fECM;
	}

	public void setEventPrivateData(final byte[] eventPrivateData) throws IllegalArgumentException {
		if (eventPrivateData == null || eventPrivateData.length == 0) {
			throw new IllegalArgumentException("eventPrivateData array cannot be null or empty");
		}
		this.eventPrivateData = eventPrivateData;
	}

	public int getEventDiskExpectedSize() {
		return evtDiskExpectedSize;
	}

	public void setEventDiskExpectedSize(final int size)
			throws InvalidParameterException {
		if (size < 0) {
			throw new InvalidParameterException(0,
					"Expected size cannot be less than 0");
		}
		evtDiskExpectedSize = size;
	}

	public int getEventDiskEstimatedSize() {
		return this.evtEstimatedSize;
	}

	public EventLocator getEventLocator() {
		return this.evtLoc;
	}

	public String getEventLongDescription() {
		return this.extEventInfo;
	}


	public int getEventStartTime() {
		return this.evtStartTime;
	}

	public int getEventType() {
		return this.evtType;
	}

	public void setEventResolutionType(final int resolutionType)
	   		throws InvalidParameterException {
		if ((resolutionType > VideoFormatType.TYPE_UHD_HLG) || (resolutionType < VideoFormatType.TYPE_SD)) {
				throw new InvalidParameterException(0,"Event Resolution Type is Not Proper");
		}
		this.eventResolutionType = resolutionType;
	}

	public int getEventResolutionType(){
		return this.eventResolutionType;
  	}

	public byte[] getEventExtendedInformation() throws DataNotAvailableException{
//[FEATURE_EXT_EVENT_INFO_START]//
	if(true)
		{
			throw new DataNotAvailableException(0,"Extended info not available");
		}
	else
//[FEATURE_EXT_EVENT_INFO_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EXT_EVENT_INFO);
		}
	}

	public DVBString getEventNameDVBString() {
		return new DVBStringImpl(this.evtName,0);
	}

	public DVBString getEventDescriptionDVBString(){
        DVBString description = null;
        if (null != this.evtDescription) {
            description = new DVBStringImpl(this.evtDescription,0);
        }
        return description;

	}

	public DVBString getEventExtendedInformationDVBString()
		throws DataNotAvailableException {
//[FEATURE_EXT_EVENT_INFO_START]//
	if(true)
		{
			throw new DataNotAvailableException(0,"Extended info not available");
		}
	else
//[FEATURE_EXT_EVENT_INFO_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EXT_EVENT_INFO);
		}

	}


    public void setEventExtendedInformation(final String extInfo)
			throws NullPointerException {
//[FEATURE_EXT_EVENT_INFO_START]//
		if (featureEnabled) {
			if (extInfo == null) {
				throw new NullPointerException();
			}
			this.extEventInfo = extInfo;
		} else
//[FEATURE_EXT_EVENT_INFO_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_EXT_EVENT_INFO);
		}

	}

	public void setOECMURL(final URL url){
	    if(url != null) {
	        this.oecmURL = url.toString();
	    }
	}

	public URL getOECMURL(){
        URL url = null;

        if (this.oecmURL != null)
        {
            try{
                url = new URL(this.oecmURL) ;
            }catch (MalformedURLException e)
            {
            }
        }

        return url;
	}

	public String[] getClassificationKeys() {
		return this.classificationKeys;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.IPEvent#getAssetInfo()
	 */
	public AssetInfo getAssetInfo() {
		return this.assetInfo;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.Event#getPrice()
	 */
	public int getPrice() {
		return this.price;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.Event#getThumbnailURL()
	 */
	public String getThumbnailURL() {
		return this.thumbnailURL;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.Event#getStarRating()
	 */
	public int getStarRating() {
		return this.starRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.Event#getYearOfRelease()
	 */
	public int getYearOfRelease() {
		return this.yearOfRelease;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.content.Content#getSource()
	 */
	public int getSource() {
		return this.contentSourceType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.content.Content#getOrigin()
	 */
	public int getOrigin() {
		return ((IPEventLocatorImpl)this.getEventLocator()).getOrigin();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.IPEvent#setContentSourceType(int)
	 */
	public void setContentSourceType(final int contentSourceType)
			throws IllegalArgumentException {
		if ((contentSourceType != ContentSourceType.TYPE_PDL)
				&& (contentSourceType != ContentSourceType.TYPE_VOD)
				&& (contentSourceType != ContentSourceType.TYPE_RESTART_TV)
				&& (contentSourceType != ContentSourceType.TYPE_CATCHUP_TV)) {
			throw new IllegalArgumentException("Invalid Source Type passed.");
		}
		this.contentSourceType = contentSourceType;
	}

	public void setCatchupEventStartTime(final long catchupEventStartTime)
			throws IllegalArgumentException {
		if (catchupEventStartTime < 0) {
			throw new IllegalArgumentException();
		}
		this.catchupEventStartTime = catchupEventStartTime;
	}

	public long getExhibitionTime() {
		return this.exhibitionTime;
	}

	public String getEpisodeTitle() {
		return this.episodeTitle;
	}

	public Locator getParentLocator() {
		return this.parentLoc;
	}

	public void setParentLocator(final Locator parentLocator)
			throws IllegalArgumentException {
		if ((parentLocator == null) || !(parentLocator instanceof LocatorImpl)) {
			throw new IllegalArgumentException();
		}
		this.parentLoc = parentLocator;
	}

	public boolean isCatchup() {
		return false;
	}

	public boolean isRestart() {
		return false;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.IPEvent#setOfferTitle()
	 */
	public void setOfferTitle(final String offerTitle)
			throws InvalidParameterException {
		if ((offerTitle == null) || (offerTitle.length() == 0)) {
			throw new InvalidParameterException(0, "Invalid Offer title");
		}
		this.offerTitle = offerTitle;
	}
	
	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.xtvsi.IPEvent#getPriceString()
	 */
	public String getPriceString() {
		if (this.priceStr == null) {
			/*
			 * Price value got from Headend is multiples of 10000 and the
			 * currency format for any assets has to be displayed with only two
			 * decimal place, so the price value is divided by 100
			 */
			long wholeVal = this.price / PRICE_CONVERSION_FACTOR;
			wholeVal = wholeVal / PRICE_CONVERSION_FACTOR;
			final long decVal = this.price % PRICE_CONVERSION_FACTOR;
			String wholeNumber = null;
			String decimalNumber = null;
			final StringBuffer wholeNumberBuff = new StringBuffer(
					Long.toString(wholeVal));
			StringBuffer decNumberBuff = null;

			if ((decVal > 0) && (decVal < 10)) {
				decNumberBuff = new StringBuffer(".0");
				decNumberBuff.append(Long.toString(decVal));
				decimalNumber = new String(decNumberBuff);
			} else if ((decVal >= 10) && (decVal < 100)) {
				decNumberBuff = new StringBuffer(".");
				decNumberBuff.append(Long.toString(decVal));
				decimalNumber = new String(decNumberBuff);
			} else {
				decNumberBuff = new StringBuffer(".00");
				decimalNumber = new String(decNumberBuff);
			}

			wholeNumberBuff.append(decimalNumber);
			wholeNumber = new String(wholeNumberBuff);
			this.priceStr = wholeNumber;
		}
		
		return this.priceStr;	
	}
	
	
	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.xtvsi.IPEvent#getCurrencySymbol()
	 */
	public String getCurrencySymbol() {
		return this.currencySymbol;
	}
	
     /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.xtvsi.IPEvent#setSeriesID(int)
     */
    public void setSeriesID(final int seriesID)
            throws IllegalArgumentException {
        if ((seriesID <= 0)) {
            throw new IllegalArgumentException("Invalid Series ID passed.");
        }
        this.seriesID = seriesID;
    }

	/*
	 * (non-Javadoc)
	 *
	 * @return integer that indicates the Asset Classification ID of the Asset.
	 */
	public int getEventClassificationID() {
		return this.evtClassificationID;
    }

	/*
	 * (non-Javadoc)
	 * Method Sets the Event Classification ID.
	 *
	 * @param integer
	 *            is passed that indicates the Asset Classification ID for the Asset
	 * @throws IllegalArgumentException
	 *             if the Asset Classification ID is not valid.
	 */
	public void setEventClassificationID(int evtClassificationID) {
		if (evtClassificationID < 0) {
			throw new IllegalArgumentException();
		}
		this.evtClassificationID = evtClassificationID;
    }
	
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.IPEvent#getEpisodeNumber()
	 */
	public int getEpisodeNumber() {
		return this.episodeNumber;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.xtvsi.IPEvent#getSeasonNumber()
	 */
	public int getSeasonNumber() {
		return this.seasonNumber;
	}

	/*
	 * (non-Javadoc)
	 *
	 * Sets the locator of an IPEventLocator.
	 */
	public void setEventLocator(Locator locator) {
		if (locator == null || !(locator instanceof EventLocator)) {
			throw new IllegalArgumentException("locator is null or locator is not instance of EventLocator");
		}
		this.evtLoc = (EventLocator) locator;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.xtvsi.IPEvent#getCMDCContentLoctor()
	 */
	public String getCMDCContentLoctor()
	{
		return this.CMDCContentLocator;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.xtvsi.IPEvent#getBillboardURL()
	 */
	public String getBillboardURL() {
		return this.billboardURL;
	}
}
