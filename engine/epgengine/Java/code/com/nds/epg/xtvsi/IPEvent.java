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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  IPEvent.java                  						*
 *  Author              :  Kirti Kitekar                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various XTV SI module	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Oct 1 2007 $ 				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import java.net.URL;

import com.nds.core.content.ContentSourceType;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventCategory;

/**
 * <p>
 * <code>IPEvent</code> is an interface represents the IP event.
 * </p>
 *
 * <p>
 * <code>IPEvent</code> interface provides the IP event methods for the events
 * or assets that are available on the server .
 * </p>
 * <p>
 * <code> IPEvent </code> interface is created to download the assets/events
 * from the OIG server. getIPEvent()API is used to create the object of type
 * IPEvent. IPEvent object properties can be set in EPG component. These
 * properties will be extracted from OIG server.
 * </p>
 *
 * <p>
 * <code>IPEvent</code> have API's to extract the information from OIG about
 * Content type (it can be trailor or movie), url, Estimated size, category,
 * rating, content, event name etc.
 * </p>
 */

public interface IPEvent extends Event {

	/**
	 * Method returns the content type of an IP event.
	 *
	 * @return integer that indicates the content type of an IP event.
	 */
	public int getEventContentType();

	/**
	 * Method sets the content type of an IP event.
	 *
	 * @param integer
	 *            that indicates the content type of an IP event.
	 *		{@link IPEventContentType}
	 * @throws InvalidParameterException
	 *             if the content type is not valid.
	 */
	public void setEventContentType(int contentType)
			throws InvalidParameterException;

	/**
	 * Method returns URL of an asset.
	 *
	 * @return string that indicates the URL of an asset.
	 */
	public String getEventURL();

	/**
	 * Method sets the URL for a IP event.
	 *
	 * @param string
	 *            that indicates the URL of an IP Event.
	 * @throws InvalidParameterException
	 *             if the URL is null.
	 */
	public void setEventURL(String url) throws InvalidParameterException;

	/**
	 * Method sets the private data of an IP event, acquired from OIG server.
	 *
	 * @param eventPrivateData
	 *            holds the private data of the IP event.
	 *
	 * @throws IllegalArgumentException
	 *             if the eventPrivateData is null.
	 */
	public void setEventPrivateData(byte[] eventPrivateData)
				throws IllegalArgumentException;

	/**
	 * Method sets the event category of an IP event.
	 *
	 * @param EventCategory
	 *            that indicates the event category of an IP event.
	 * @throws InvalidParameterException
	 *             if the event cateogry is not valid.
	 */
	public void setEventCategory(EventCategory eventCategory)
			throws InvalidParameterException;

	/**
	 * Method sets the event rating of an IP event.
	 *
	 * @param integer
	 *            is passed that indicates the event rating of an IP event.
	 * @throws InvalidParameterException
	 *             if the rating is not valid.
	 */
	public void setEventRating(int eventRating)
			throws InvalidParameterException;

	/**
	 * Method sets the event content of an IP event.
	 *
	 * @param integer
	 *            is passed that indicates the event content of an IP event.
	 * @throws InvalidParameterException
	 *             if the event content is not valid.
	 */
	public void setEventContent(int eventContent)
			throws InvalidParameterException;

	/**
	 * Method sets the event duration of an IP event.
	 *
	 * @param integer
	 *            is passed that indicates the duration of the IP event in milli
	 *            seconds.
	 * @throws InvalidParameterException
	 *             if the event duration is not valid.
	 */
	public void setEventDuration(int eventDuration)
			throws InvalidParameterException;

	/**
	 * Method sets the name of an IP event.
	 *
	 * @param string
	 *            is passed that indicates the name of an IP event.
	 * @throws InvalidParameterException
	 *             if the event name is null.
	 */
	public void setEventName(String eventName) throws InvalidParameterException;

	/**
	 * Method sets the description of an IP event.
	 *
	 * @param string
	 *            is passed that indiactes description of an IP event.
	 * @throws InvalidParameterException
	 *             if the event description is null.
	 */
	public void setEventDescription(String eventDescription)
			throws InvalidParameterException;

	/**
	 * User should call this method if the IP Event is part of series with
	 * isSeries as true.
	 *
	 * @param boolean.
	 *            True if part of series. .
	 */
	public void setSeriesEvent(boolean isSeries);

	/**
	 * Method returns the disk estimated size.
	 *
	 * @return integer that indicates the estimated size.
	 */
	public int getEventDiskEstimatedSize();

	/**
	 * Method returns the Event Catalog ID.
	 *
	 * @return integer that indicates the Asset Catalog ID of the Asset.
	 */
	public int getEventCatalogID();

	/**
	 * Method Sets the Event Catalog ID.
	 *
	 * @param integer
	 *            is passed that indicates the Asset Catalog ID for the Asset
	 * @throws InvalidParameterException
	 *             if the asset catalog ID is not valid.
	 */
	public void setEventCatalogID(int evtCatalogID)
			throws InvalidParameterException;

	/**
	 * Method returns the Event Program ID.
	 *
	 * @return integer that indicates the Asset Program ID of the Asset.
	 */
	public int getEventProgramID();

	/**
	 * Method Sets the Event Program ID.
	 *
	 * @param integer
	 *            is passed that indicates the Asset Program ID for the Asset.
	 * @throws InvalidParameterException
	 *             if the asset program ID is not valid.
	 */
	public void setEventProgramID(int evtProgramID)
			throws InvalidParameterException;

	/**
	 * Method returns the Group Programme ID.
	 *
	 * @return integer that indicates the Group Programme ID for the same group
	 *         of events/assets.
	 */
	public int getGroupProgramID();

	/**
	 * Method Sets the Group Programme ID.
	 *
	 * @param integer
	 *            is passed that indicates the Group Programme ID for the group
	 *            of events/assets belongs to same group.
	 * @throws InvalidParameterException
	 *             if the Group Programme ID is not valid.
	 */
	public void setGroupProgramID(int groupProgrammeID)
			throws InvalidParameterException;

	/**
	 * Get the asset id of the asset associated with this IP Event. It will
	 * return a valid asset ID only if it has been previously set.
	 *
	 * @return byte array representing the asset ID of the IP event.
	 */
	public byte[] getAssetID();

	/**
	 * Set the asset id of the asset associated with this IP Event.
	 *
	 * @param assetID -
	 *            ID of the asset associated with this event.
	 * @throws InvalidParameterException
	 *             if the assetID is null.
	 */
	public void setAssetID(byte[] assetID) throws InvalidParameterException;

	/**
	 * Get the FECM assoicated with this IP Event. It will return a valid FECM
	 * string only if it has been previously set. The FECM can be obtained by
	 * OIG query and set with IP Event using setFECM(String fecm).
	 *
	 * @return - byte array representing the FECM associated with this IP Event.
	 */
	public byte[] getFECM();

	/**
	 * Set the FECM string for this IP Event. The FECM can be obtained by OIG
	 * query.
	 *
	 * @param fecm -
	 *            byte array representing the FECM for this IP Event.
	 * @throws InvalidParameterException -
	 *             if the FECM string is null.
	 */
	public void setFECM(byte[] fecm) throws InvalidParameterException;

	/**
	 * Get the expected size of the IP Event. This size is used for disk
	 * reservation at the time of booking, so that disk conflicts can be
	 * resolved.
	 *
	 * @return the expected event size in KB.
	 */
	public int getEventDiskExpectedSize();

	/**
	 * Set the expected size of the IP Event. This size is used for disk
	 * reservation at the time of booking, so that disk conflicts can be
	 * resolved.
	 *
	 * @param size
	 *            the expected event size in KB.
	 * @throws InvalidParameterException
	 */
	public void setEventDiskExpectedSize(int size)
			throws InvalidParameterException;

     /**
       * Set the Asset resloution Type of the IP Event. This type is used to set the
       * service type at the time of IP Event booking.
       *
       * @param videoFormatType
       *            the expected content Type
       *            [VideoFormatType.TYPE_SD /VideoFormatType.TYPE_HD /VideoFormatType.TYPE_3D_HD_FC/VideoFormatType.TYPE_UHD_4K/
       *             VideoFormatType.TYPE_UHD_HDR10/VideoFormatType.TYPE_UHD_HDR10_PLUS/VideoFormatType.TYPE_UHD_HLG].
       *
       * @throws InvalidParameterException
       */
       public void setEventResolutionType(int resolutionType) throws InvalidParameterException;

     /**
       * Get the asset resloution type of the IP Event. This type is used to
       * set the service type at the time of IP event booking.
       *
       * @return the content Type [VideoFormatType.TYPE_SD/VideoFormatType.TYPE_HD/VideoFormatType.TYPE_3D_HD_FC/VideoFormatType.TYPE_UHD_4K/
       *                           VideoFormatType.TYPE_UHD_HDR10/VideoFormatType.TYPE_UHD_HDR10_PLUS/VideoFormatType.TYPE_UHD_HLG].
       */
       public int getEventResolutionType();

       /**
        * Application should set OECM URL during booking of a PDL asset, if
        * OECM [On demand entitlement control message] information is stored on
        * CDN[Content Distribution Network]. This URL will be used to fetch the
        * ECM during asset download.
        * OECM files for a PDL scrambled content needs to be fetched from the
        * URL mentioned in OIG for the respective content and offer. The
        * Application should use OIG interface getAssetFecm to retrive the OECM URL.
        * If application passes null, then OECM will be fetched from NDS server.
        *
        * @param url the new OECM URL
        */
       public void setOECMURL(URL url);

       /**
        * Get the asset/offer OECM [On demand entitlement control message] URL.
        * If application has not set the URL {@link com.nds.epg.xtvsi.IPEvent#setOECMURL(URL url)},
        * then this method will retun null URL object.
        * @return the OECM URL
        */
       public URL getOECMURL();

	/**
	 * Method provides the extra asset related information associated with this
	 * event.
	 *
	 * @return the assetInfo i.e. {@link AssetInfo}
	 */
	public AssetInfo getAssetInfo();

	/**
	 * Method sets the content source type of an IP event.
	 *
	 * @param contentSourceType
	 *            that indicates the content source type of an IP event.
	 *            {@link ContentSourceType#TYPE_PDL} or
	 *            {@link ContentSourceType#TYPE_VOD} or
	 *            {@link ContentSourceType#TYPE_RESTART_TV} or
	 *            {@link ContentSourceType#TYPE_CATCHUP_TV}
	 * @throws IllegalArgumentException
	 *             if the content type is not valid.
	 */
	public void setContentSourceType(int contentSourceType)
			throws IllegalArgumentException;

	/**
	 * Method sets extended information of an IP event with XTV via Engine. EPG
	 * gets extEventInfo from OIG server. <br>
	 * Once event is booked with XTV, EPG can get extended info using
	 * {@link DiskEvent#getEventExtendedInformation()}/
	 * {@link DiskEvent#getEventExtendedInformationDVBString()} <br>
	 *
	 * Note: <br>
	 * 1. On mchai, a string of length maximum 64k can be allocated <br>
	 * 2. Engine sets a string of length maximum
	 * EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN with XTV
	 * (EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN is project configurable value) <br>
	 *
	 * @param extEventInfo
	 *            indicates extended synopsis of an IP event.
	 * @throws NullPointerException
	 *             if extEventInfo string is null
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_EXT_EVENT_INFO is not enabled
	 */
	public void setEventExtendedInformation(String extEventInfo);

	/**
	 * Method sets the start time(time when it was broadcasted - UTC format)
	 * of a catchup event.
	 *
	 * @param integer
	 *            is passed that indicates the start time of the catchup in UTC.
	 * @throws IllegalArgumentException
	 *             if the time is less than zero.
	 */
	public void setCatchupEventStartTime(long catchupEventStartTime);

	/**
	 * Method to get the episode title for the episode if it a part of series.
	 * If it is not part of series then episode title will be null.
	 *
	 * @return the episodeTitle.
	 */
	public String getEpisodeTitle();

	/**
	 * Method to set parent locator of an event
	 *
	 * @param parentLocator
	 *            parent locator of the event
	 * @throws IllegalArgumentException
	 *             If parentLocator object is null
	 */
	public void setParentLocator(Locator parentLocator);

    	/**
	 * Method informs whether it is a Catchup event or not.
	 *
	 * @return boolean value TRUE if event is catchup otherwise FALSE.
	 */
	public boolean isCatchup();
	
	/**
	 * Method informs whether it is a Restart event or not.
	 * 
	 * @return boolean value TRUE if event is restart otherwise FALSE.
	 */
	public boolean isRestart();

	/**
	 * Method sets the Offer title of an IP event, by which it has been
	 * purchased. If application calls this method the Offer title will be set
	 * in NVRAM Purchase history instead of Event name, based on the feature
	 * diversity defined in the lower layer.
	 *
	 * @param string
	 *            The offer name of an IP event to be stored.
	 * @throws InvalidParameterException
	 *             if the offer name is null.
	 */
	public void setOfferTitle(String offerTitle)
			throws InvalidParameterException;

	/**
	 * Method to get the price of the content if it is a paid content.
	 * 
	 * <p>
	 * Price string returned will have maximum two decimal places.
	 * </p>
	 * 
	 * @return the price
	 */
	public String getPriceString();
	
	/**
	 * Method to get the currency symbol for the group content.
	 * 
	 * <p>
	 * This field is used to display the currency format to the user.
	 * </p>
	 * 
	 * @return the currencySymbol
	 */
	public String getCurrencySymbol();
	/**
	 * Method to set the series ID.
	 * 
	 * <p>
	 * This field is used to set Series ID of an event.
	 * </p>
	 * 
	 * @throws IllegalArgumentException
	 *             If series Id is less than or equal to Zero
	 * @return void
	 */
	public void setSeriesID(int seriesID)
            throws IllegalArgumentException;

	/**
	 * Method returns the Event Classification ID.
	 *
	 * @return integer that indicates the Asset Classification ID of the Asset.
	 */
	public int getEventClassificationID();

	/**
	 * Method Sets the Event Classification ID.
	 *
	 * @param integer
	 *            is passed that indicates the Asset Classification ID for the Asset
	 * @throws IllegalArgumentException
	 *             if the Asset Classification ID is not valid.
	 */
	public void setEventClassificationID(int evtClassificationID);

	/**
	 * Method returns the episode number for the given event.
	 *
	 * @return the episode number that application can use to display.
	 */
	public int getEpisodeNumber();

	/**
	 * Method returns the season number for the given event.
	 *
	 * @return the season number that application can use to display.
	 */
	public int getSeasonNumber();

	/**
	 * Method to set IPEventLocator of an ip event by epg. <b>NOTE:</b> In REPG
	 * implementation, IPEvent is instantiated by epg instead of firing content
	 * list query because IPEvent content id and content instance id are inputs
	 * for offers query, content details query and URI query. IPEVentLocator is
	 * an attribute of IPEvent so it has default value at the time of IPEvent
	 * instantiation by epg. EPG is creating IPEventLocator with programId using
	 * helper API { @link ContentUtil#getLocator(LocatorCreationParam)} and
	 * overrides the default value of IPEventLocator.
	 *
	 * @param locator
	 *            locator of the IPEventLocator
	 * @throws IllegalArgumentException
	 *             If Either locator object is null or EventLocator 
	 */
	public void setEventLocator(Locator locator);

	/**
	 * Method returns the CMDC content loctor, Polulated during content list query.
	 * This locator can be used  again in content list query to get next item.
	 * 
	 * @return the CMDCContentLocator string
	 */
	public String getCMDCContentLoctor();

	/**
	 * Method returns classification key string array list.
	 * This keys are used to show the packshot image in the asset listing screen.
	 *
	 * NOTE: When there is no classification key for any asset, will get empty string array.
	 *
	 * @return the ClassificationKeys string array.
	 */
	public String[] getClassificationKeys();

	/**
	 * Method returns the bill board URL for the given event.
	 *
	 * @return the billboardURL that application can use to display the image.
	 */
	public String getBillboardURL();
}
