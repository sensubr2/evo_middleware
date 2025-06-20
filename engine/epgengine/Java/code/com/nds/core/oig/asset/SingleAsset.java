/*******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig.asset								*
 *  File Name           :  SingleAsset.java										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represen single asset						*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.net.MalformedURLException;
import java.util.StringTokenizer;

import com.nds.core.oig.OIGClient;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.vod.Asset;
import com.nds.core.vod.SessionParameters;

/**
 * This class represents a Single Asset.
 * 
 * VOD content is identified for inclusion in a catalogue that can be accessed
 * by the subscribers. VOD content that is displayed within the Catalogue is
 * known as an Asset.
 * 
 */
public class SingleAsset {

	// Asset program identitifer
	// Size 32 bits
	private int assetProgrammeId;

	// Parental rating of the asset
	// 8 bits
	private int parentalRating;

	// The duration of the event is seconds divided by 2.
	// 16 bits
	private int duration;

	// The asset default selling price
	// 16 bits
	private int price;

	// Telephone code to use for OPPV purchase
	private int telephoneCode;

	// Indicates if this asset has related media
	// 1 bit
	private boolean hasMedia;

	// Flag to indicate whether asset is purchasable through IPPV
	// 1 bit
	private boolean isIppv;

	// Flag to indicate whether asset is purchasable through OPPV
	// 1 bit
	private boolean isOppv;

	// Flag to indicate if the asset has a free offer i.e. has no associated CA.
	private boolean isFree;

	// Flag to indicate whether asset is viewable through subscription. Renjitha
	private boolean subscribable;

	// Asset type
	// 0 - Single Asset
	// 1 - Collapsed Asset
	// 2 - Collection Asset
	// 3 - Group Asset

	private byte assetType;

	// The EPG info bits
	private byte[] epgInfoBits;

	// The exhibition date and time of the asset in epoch time
	private int exhibitionDateTime;

	// Asset name
	private String assetName;

	// Branding name
	private String brandName;

	// The chart position, rank, of the asset within a ranking/editorially
	// controlled classification
	private int rank;

	// The rank text of the asset within a ranking/editorially controlled scheme
	private String rankText;

	// The order number (eg. episode number) of the asset within the group
	// 7 bits
	private int orderNum;

	// The episode title text of the asset
	private String episodeTitle;

	// The series info text
	private String seriesInfo;

	// Private data
	private byte[] privateData;

	// isPurchased flag

	private ExtendedInfo extendedInfo = null;

	private ExtendedInfoEx extendedInfoEx = null;

	private DeliveryInfo deliveryInfo = null;

	private FECM fecm = null;

	boolean isPurchased = false;

	SessionParameters sessionParameters = null;

	// PurchaseListener purchaseListener = null;
	public SingleAsset() {
		/* Default constructor */
	}

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	protected SingleAsset(SingleAsset s) {
		this.assetName = s.getName();
		this.assetProgrammeId = s.getProgrammeID();
		this.assetType = s.getType();
		this.brandName = s.getBrandName();
		this.duration = s.getDuration();
		this.epgInfoBits = s.getEPGInfoBits();
		this.episodeTitle = s.getEpisodeTitle();
		this.exhibitionDateTime = s.getExhibitionDateTime();
		this.hasMedia = s.hasMedia();
		this.isFree = s.isFree();
		this.isIppv = s.isIPPV();
		this.isOppv = s.isOPPV();
		this.orderNum = s.getOrderNumber();
		this.parentalRating = s.getParentalRating();
		this.price = s.getPrice();
		this.privateData = s.getPrivateData();
		this.rank = s.getRank();
		this.rankText = s.getRankText();
		this.seriesInfo = s.getSeriesInfo();
		this.subscribable = s.isSubscribable();
		this.telephoneCode = s.getTelephoneCode();
	}

	/**
	 * Returns the asset programme id
	 * 
	 * @return asset programme id.
	 */
	public int getProgrammeID() {
		return assetProgrammeId;
	}

	/**
	 * Sets the asset id.
	 * 
	 * @param assetId
	 */
	public void setProgrammeID(int assetProgrammeId) {
		this.assetProgrammeId = assetProgrammeId;
	}

	/**
	 * Returns the duration in seconds.
	 * 
	 * @return duration
	 */
	public int getDuration() {
		return duration;
	}

	/**
	 * Sets the duration of the event in seconds divided by 2.
	 * 
	 * @param duration
	 */
	public void setDuration(int duration) {
		this.duration = duration;
	}

	/**
	 * Returns true if this asset has media else false
	 * 
	 * @return media availability
	 */
	public boolean hasMedia() {
		return hasMedia;
	}

	/**
	 * Sets whether this asset has related media.
	 * 
	 * @param hasMedia
	 */
	void setHasMedia(boolean hasMedia) {
		this.hasMedia = hasMedia;
	}

	/**
	 * Returns true if this asset is purchasable through IPPV else false.
	 * 
	 * @return ippv
	 */
	public boolean isIPPV() {
		return isIppv;
	}

	/**
	 * Sets the flag to inidicate if asset is purchasable through IPPV
	 * 
	 * @param ippv
	 */
	void setIPPV(boolean ippv) {
		this.isIppv = ippv;
	}

	/**
	 * Returns true if this asset is purchasable through OPPV else false.
	 * 
	 * @return oppv
	 */
	public boolean isOPPV() {
		return isOppv;
	}

	/**
	 * Sets the flag to inidicate if asset is purchasable through OPPV
	 * 
	 * @param oppv
	 */
	void setOPPV(boolean oppv) {
		this.isOppv = oppv;
	}

	/**
	 * Returns the parental rating value of the asset.
	 * 
	 * @return paretnal rating
	 */
	public int getParentalRating() {
		return parentalRating;
	}

	/**
	 * Sets the paretnal rating value of the asset.
	 * 
	 * @param parentalRating
	 */
	void setParentalRating(int parentalRating) {
		this.parentalRating = parentalRating;
	}

	/**
	 * Returns the default selling price of the asset.
	 * 
	 * @return price
	 */
	public int getPrice() {
		return price;
	}

	/**
	 * Sets the asset default selling price
	 * 
	 * @param price
	 */
	void setPrice(int price) {
		this.price = price;
	}

	/**
	 * Returns the telephone code that will be used for OPPV purchase.
	 * 
	 * @return telephone code
	 */
	public int getTelephoneCode() {
		return telephoneCode;
	}

	/**
	 * Sets the telephone code to purchase for OPPV purchase.
	 * 
	 * @param telephoneCode
	 */
	void setTelephoneCode(int telephoneCode) {
		this.telephoneCode = telephoneCode;
	}

	/**
	 * Returns the asset type.
	 * 
	 * @return asset type
	 */
	public byte getType() {
		return assetType;
	}

	/**
	 * Sets the asset type<br>
	 * 
	 * @param type
	 *            Asset Type object
	 */
	public void setType(byte type) {
		assetType = type;
	}

	/**
	 * Returns the asset name.
	 * 
	 * @return asset name
	 */
	public String getName() {
		String assetName = this.assetName.replace((char) 0x87, (char) 32);
		assetName = assetName.replace((char) 0x86, (char) 32);
		return assetName.trim();
	}

	/**
	 * Returns the asset name.
	 * 
	 * @param assetName
	 */
	void setName(String assetName) {
		this.assetName = assetName;
	}

	/**
	 * Returns the asset's brand name
	 * 
	 * @return asset brand name
	 */
	public String getBrandName() {
		return brandName;
	}

	/**
	 * Sets the brand name of the asset.
	 * 
	 * @param brandingName
	 */
	void setBrandName(String brandingName) {
		this.brandName = brandingName;
	}

	/**
	 * Returns the epg info bits.
	 * 
	 * @return epg info bits
	 */
	public byte[] getEPGInfoBits() {
		return epgInfoBits;
	}

	/**
	 * Sets the epfInfoBits. In an XSI these 4 bytes shall represent a 32-bit
	 * unsigned value with meanings as defined in Table 57: XSI epg_info_bits
	 * Definition. In other systems they are broadcaster defined.
	 * 
	 * @param epgInfoBits
	 */
	void setEPGInfoBits(byte[] epgInfoBits) {
		this.epgInfoBits = epgInfoBits;
	}

	/**
	 * Returns the rank of the asset within a ranking/editorially controlled
	 * classification.
	 * 
	 * @return rank
	 */
	public int getRank() {
		return rank;
	}

	/**
	 * Sets the chart position, rank, of the asset within a ranking/editorially
	 * controlled classification.
	 * 
	 * @param rank
	 */
	void setRank(int rank) {
		this.rank = rank;
	}

	/**
	 * Returns the rank text of the asset within a ranking/editorially
	 * controlled scheme.
	 * 
	 * @return rank text
	 */
	public String getRankText() {
		return rankText;
	}

	/**
	 * Sets the rank text of the asset within a ranking/editorially controlled
	 * scheme.
	 * 
	 * @param rankText
	 */
	void setRankText(String rankText) {
		this.rankText = rankText;
	}

	/**
	 * Returns the exhibition date time of the asset in epoch time.
	 * 
	 * @return exhibition Date and Time
	 */
	public int getExhibitionDateTime() {
		return exhibitionDateTime;
	}

	/**
	 * Sets the exhibition date time of the asset in epoch time.
	 * 
	 * @param exhibitionDateTime
	 */
	void setExhibitionDateTime(int exhibitionDateTime) {
		this.exhibitionDateTime = exhibitionDateTime;
	}

	/**
	 * Returns true if this asset if free else false.
	 * 
	 * @return
	 */
	public boolean isFree() {
		return isFree;
	}

	/**
	 * Sets the flag to indicate if the asset has a free offer i.e. has no
	 * associated CA.
	 * 
	 * @param free
	 */
	void setFree(boolean free) {
		this.isFree = free;
	}

	/**
	 * Returns the order number (episode number) of the asset within the group.
	 * 
	 * @return order number
	 */
	public int getOrderNumber() {
		return orderNum;
	}

	/**
	 * Sets the order number (episode number) of the asset within the group.
	 * 
	 * @param orderNum
	 */
	void setOrderNumber(int orderNum) {
		this.orderNum = orderNum;
	}

	/**
	 * Returns the episode title
	 * 
	 * @return episode title
	 */
	public String getEpisodeTitle() {
		return episodeTitle;
	}

	/**
	 * Sets the episode_title text of the asset.
	 * 
	 * @param episodeTitle
	 */
	void setEpisodeTitle(String episodeTitle) {
		this.episodeTitle = episodeTitle;
	}

	/**
	 * Returns the series_info text of the asset
	 * 
	 * @return series info
	 */
	public String getSeriesInfo() {
		return seriesInfo;
	}

	/**
	 * Sets the series_info text of the asset
	 * 
	 * @param seriesInfo
	 */
	void setSeriesInfo(String seriesInfo) {
		this.seriesInfo = seriesInfo;
	}

	/**
	 * Sets the private data for this asset
	 * 
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * Returns the private data of this asset
	 * 
	 * @return private data
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * This method will send the asset extended info request to OIGServer. The
	 * caller will be notified once the response/error is received from OIG
	 * Server. The response for this request should be retrieved from the passed
	 * parameter 'request'.
	 * 
	 * @param requestListener
	 * @throws OIGException
	 */
	public void requestExtendedInfo(RequestListener requestListener)
			throws OIGException, MalformedURLException {
		final ExtendedInfoRequest request = new ExtendedInfoRequest(assetProgrammeId);
		final ResponseCachingListener eiRequestListener = new ResponseCachingListener(
				requestListener);
		OIGClient.getInstance().sendRequest(request, eiRequestListener);
	}

	/**
	 * This method will send the asset extended info ex request to OIGServer.
	 * The caller will be notified once the response/error is received from OIG
	 * Server. The response for this request should be retrieved from the passed
	 * parameter 'request'.
	 * 
	 * @param requestListener
	 * @throws OIGException
	 */
	public void requestExtendedInfoEx(
			ExtendedInfoExRequest extendedInfoExRequest,
			RequestListener requestListener) throws OIGException,
			MalformedURLException {
		extendedInfoExRequest.setID(extendedInfo.getId());
		extendedInfoExRequest.setID(extendedInfo.getProviderId());
		final ResponseCachingListener eiRequestListener = new ResponseCachingListener(
				requestListener);
		OIGClient.getInstance().sendRequest(extendedInfoExRequest,
				eiRequestListener);
	}

	/**
	 * This method will send the asset delivery info request to OIGServer. The
	 * caller will be notified once the response/error is received from OIG
	 * Server. The response for this request should be retrieved from the passed
	 * parameter 'request'.
	 * 
	 * @param request
	 * @throws OIGException
	 */
	public void requestDeliveryInfo(RequestListener requestor)
			throws OIGException, MalformedURLException {
		final DeliveryListRequest request = new DeliveryListRequest(getProgrammeID());
		request.setCount((short) 1);
		OIGClient.getInstance().sendRequest(request, requestor);
	}

	/**
	 * This method will send the asset media list request to OIGServer. The
	 * caller will be notified once the response/error is received from OIG
	 * Server. The response for this request should be retrieved from the passed
	 * parameter 'request'.
	 * 
	 * @param request
	 * @throws OIGException
	 */
	public void requestMediaList(AssetMediaListRequest request,
			RequestListener requestor) throws OIGException,
			MalformedURLException {
		OIGClient.getInstance().sendRequest(request, requestor);
	}

	/**
	 * This method will send the asset offers request to OIGServer. The caller
	 * will be notified once the response/error is received from OIG Server. The
	 * response for this request should be retrieved from the passed parameter
	 * 'request'.
	 * 
	 * @param request
	 * @throws OIGException
	 */
	public void requestOffers(OfferListRequest request,
			RequestListener requestor) throws OIGException,
			MalformedURLException {
		request.setID(getProgrammeID());
		OIGClient.getInstance().sendRequest(request,
				new ResponseCachingListener(requestor));
	}

	/**
	 * sets whether this asset is purchased
	 */
	void setIsPurchased(boolean isPurchased) {
		this.isPurchased = isPurchased;
	}

	/**
	 * To check whether the asset is purchased or not
	 * 
	 * @return boolean that indicates whether the asset is purchased or not
	 */
	public boolean isPurchased() {
		return this.isPurchased;
	}

	/**
	 * 
	 */
	public boolean equals(Object otherObj) {
		if (otherObj instanceof SingleAsset) {
			final SingleAsset obj = (SingleAsset) otherObj;
			if (this.assetProgrammeId == obj.getProgrammeID()
					&& this.assetName.equals(obj.getName())) {
				return true;
			}
		}
		return false;
	}

	/** Renjitha * */

	/**
	 * Returns true is asset is subscribable
	 * 
	 */
	public boolean isSubscribable() {
		return subscribable;
	}

	/**
	 * @param subscribable
	 *            The subscribable to set.
	 */
	void setSubscribable(boolean subscribable) {
		this.subscribable = subscribable;
	}

	/**
	 * Returns the user nibble-1 if available, else throws OIGException.
	 * 
	 * @return user nibble-1
	 * @throws OIGException
	 *             if no user nibble available
	 */
	public byte getUserNibble1() throws OIGException {
		if ((privateData != null) && (privateData.length >= 3)
				&& (privateData[0] == 0x02)) {
			return (byte) ((privateData[2] & 0xF0) >> 4);
		} else {
			throw new OIGException(OIGException.USER_NIBBLE_NOT_AVAILABLE);
		}
	}

	/**
	 * Returns the user nibble-2 if available, else throws OIGException.
	 * 
	 * @return user nibble-2
	 * @throws OIGException
	 *             if no user nibble available
	 */
	public byte getUserNibble2() throws OIGException {
		if (privateData != null && privateData.length >= 3
				&& privateData[0] == 0x02) {
			return (byte) (privateData[2] & 0x0F);
		} else {
			throw new OIGException(OIGException.USER_NIBBLE_NOT_AVAILABLE);
		}
	}

	// For test
	public String toString() {
		return this.assetProgrammeId + "  " + this.assetName;
	}

	/**
	 * Returns true if asset is High Definition asset else return false.
	 * 
	 * @return
	 */
	public boolean isHD() {
		if (epgInfoBits != null && epgInfoBits.length >= 3) {
			return (epgInfoBits[0] & 0x01) != 0 ? true : false;
		}
		return false;
	}

	/**
	 * Get Asset object [com.nds.core.vod.Asset]which is used for Session
	 * Creation
	 * 
	 * @return asset object.
	 * @throws OIGException
	 */
	public Asset getAsset() throws OIGException {
		com.nds.core.vod.Asset asset = null;
		if ((extendedInfo != null) /* && (deliveryInfo!= null) */) {
			// String uriString [] = parseURIString(deliveryInfo.getURI());
			// if(uriString == null || uriString.length !=3)
			// throw new VODException("Invalid URI Found");

			asset = new com.nds.core.vod.Asset();
			final int serviceID = 0xFFFF;
			final int transportStreamID = 0xFFFF;
			final int originalNetworkID = 0xFFFF;

			asset.setServiceInfo(serviceID, transportStreamID,
					originalNetworkID);
			/* asset.setID(extendedInfo.getId()); */
			if (fecm != null) {
				asset.setID(fecm.getPhysicalContentID());
			}

		}
		return asset;
	}

	/**
	 * Get SessionParameters [com.nds.core.vod.Sessionparameters] which is used
	 * in Session creation.
	 * 
	 * @return SessionParameters which is used in VOD Session creation.
	 * @throws OIGException
	 */
	public SessionParameters getSessionParams() throws OIGException {

		if (sessionParameters != null) {
			if (fecm != null) {

				sessionParameters.setFECM(fecm.getPayLoad());

			}
		} else {
			sessionParameters = new com.nds.core.vod.IPSessionParam();

			if (getType() == OIGConstants.ASSET_TYPE_SINGLE) {
				sessionParameters
						.setContentType(com.nds.core.vod.SessionParameters.CONTENT_TYPE_MOVIE);
			} else if (getType() == OIGConstants.MEDIA_INFO_SUBTYPE_TRAILER) {
				sessionParameters
						.setContentType(com.nds.core.vod.SessionParameters.CONTENT_TYPE_TRAILER);
			}

			if (isFree()) {
				sessionParameters.setCAMode(SessionParameters.CA_MODE_CLEAR);
			} else {
				sessionParameters
						.setCAMode(SessionParameters.CA_MODE_ENCRYPTED);
			}

			if (fecm != null)
				sessionParameters.setFECM(fecm.getPayLoad());
		}
		return sessionParameters;
	}

	private String[] parseURIString(String uri) {
		String uriString[] = new String[3];
		final StringTokenizer tokenizedString = new StringTokenizer(uri, "&", false);
		while (tokenizedString.hasMoreTokens()) {
			final String str = tokenizedString.nextToken();
			if (str.startsWith("Service=")) {
				final int strLen = "Service=".length();
				uriString[0] = str.substring(strLen);
			} else if (str.startsWith("OfferingID=")) {
				final int strLen = "OfferingID=".length();
				uriString[1] = str.substring(strLen);
			} else if (str.startsWith("Type=")) {
				final int strLen = "Type=".length();
				uriString[2] = str.substring(strLen);
			}
		}
		return uriString;
	}

	class ResponseCachingListener implements RequestListener {

		RequestListener requestListener = null;

		public ResponseCachingListener(RequestListener requestListener) {
			this.requestListener = requestListener;
		}

		public void eventRecieved(ResponseEvent responseEvent) {
			if (responseEvent.getType() == OIGConstants.REQUEST_TYPE_ASSET_EXINFO) {
				extendedInfo = (ExtendedInfo) responseEvent.getResponse();
			} else if (responseEvent.getType() == OIGConstants.REQUEST_TYPE_ASSET_EXINFO_EX) {
				extendedInfoEx = (ExtendedInfoEx) responseEvent.getResponse();
			} else if (responseEvent.getType() == OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST) {
				// System.out.println("ResponseCachingListener.eventRecieved()
				// REQUEST_TYPE_ASSET_OFFER_LIST");
				final OfferList offerList = (OfferList) responseEvent.getResponse();
				for (int count = 0; count < offerList.size(); count++) {
					try {
						final Offer offer = (Offer) offerList.next();
						offer.setSingleAsset(SingleAsset.this);
					} catch (OIGException e1) {
						e1.printStackTrace();
					}
				}
			}
			requestListener.eventRecieved(responseEvent);
		}

	}

	void setFECM(FECM fecm) {
		this.fecm = fecm;
		if (sessionParameters != null && fecm != null)
			sessionParameters.setFECM(fecm.getPayLoad());
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
