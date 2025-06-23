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
 *  File Name           :  offer.java											*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent aasset offer information			*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import java.net.MalformedURLException;
//[FEATURE_IVG_START]//
import com.nds.core.iVideoGuard.IVGCaStatus;
//[FEATURE_IVG_END]//
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.core.ip.IPRequest;
import com.nds.core.ip.IPResponse;
import com.nds.core.ip.IPResponseListener;
import com.nds.core.ip.ServerInfo;
import com.nds.core.oig.OIGClient;
import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.Request;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.oig.StatusListener;
import com.nds.core.util.Base64;
import com.nds.core.Environment;

/**
 * This class holds the attributes of an asset offer. Note : This class is under
 * review and subject to change in near future. Changes may occur with respect
 * to purchase flows.
 */
public final class Offer {
	private int offerNo;

	private int offerStartDateTime;

	private int offerExpiryDateTime;

	private boolean ippv;

	private boolean oppv;

	private boolean free;

	private static final String FECM_TAG = "?fecm=";

	// flag isSubscribable
	private boolean isSubscribable;

	// The description of the offer.
	private String description;

	private byte[] privateData;
	
	int type;

	OIGResponceListener oiListener = new OIGResponceListener();

	SingleAsset asset = null;

	FECM fecm;

	SingleAsset getVod2Asset() {
		return asset;
	}

	void setSingleAsset(SingleAsset asset) {
		this.asset = asset;
		if (fecm != null && this.asset != null)
			this.asset.setFECM(fecm);
	}

	private StatusListener statusListener;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	Offer() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * Returns the description of the offer.
	 *
	 * @return description
	 */
	public String getDescription() {
		return description;
	}

	/**
	 * Sets the description of the offer.
	 *
	 * @param description
	 */
	void setDescription(String description) {
		this.description = description;
	}

	/**
	 * Returns true if the offer is free else false
	 *
	 * @return true if the offer is free else false
	 */
	public boolean isFree() {
		return free;
	}

	/**
	 * Sets the flag that indicates whether the offer is free i.e. has no
	 * associated CA.
	 *
	 * @param free
	 */
	void setFree(boolean free) {
		this.free = free;
	}

	/**
	 * Returns true if the offer is IPPV else false
	 *
	 * @return true if the offer is IPPV else false
	 */
	public boolean isIPPV() {
		return ippv;
	}

	/**
	 * Sets the flag that indicates whether the offer is purchasable through
	 * IPPV.
	 *
	 * @param ippv
	 */
	void setIPPV(boolean ippv) {
		this.ippv = ippv;
	}

	/**
	 * Returns the expiry time of the offer in epoch time.
	 *
	 * @return expiry time
	 */
	public int getOfferExpiryDateTime() {
		return offerExpiryDateTime;
	}

	/**
	 * Sets the expiry time of the offer in epoch time.
	 *
	 * @param offerExpiryDateTime
	 */
	void setOfferExpiryDateTime(int offerExpiryDateTime) {
		this.offerExpiryDateTime = offerExpiryDateTime;
	}

	/**
	 * Returns Asset offer number.
	 *
	 * @return asset offer number.
	 */
	public int getOfferNo() {
		return offerNo;
	}

	/**
	 * Sets Asset offer number.
	 *
	 * @param offerNo
	 */
	void setOfferNo(int offerNo) {
		this.offerNo = offerNo;
	}

	/**
	 * Returns the startF time of the offer in epoch time.
	 *
	 * @return
	 */
	public int getOfferStartDateTime() {
		return offerStartDateTime;
	}

	/**
	 * Sets the start time of the offer in epoch time.
	 *
	 * @param offerStartDateTime
	 */
	void setOfferStartDateTime(int offerStartDateTime) {
		this.offerStartDateTime = offerStartDateTime;
	}

	/**
	 * Returns true if the offer is OPPV else false
	 *
	 * @return true if the offer is OPPV else false
	 */
	public boolean isOPPV() {
		return oppv;
	}

	/**
	 * Sets the flag that indicates whether the offer is purchasable through
	 * OPPV.
	 *
	 * @param oppv
	 */
	void setOPPV(boolean oppv) {
		this.oppv = oppv;
	}

	/**
	 * Returns private data
	 *
	 * @return private data
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets private data
	 *
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * @return Returns the isSubscribable.
	 */
	public boolean isSubscribable() {
		return isSubscribable;
	}

	/**
	 * @param isSubscribable
	 *            The isSubscribable to set.
	 */
	void setSubscribable(boolean isSubscribable) {
		this.isSubscribable = isSubscribable;
	}

	public String toString() {
		final StringBuffer s = new StringBuffer();
		s
				.append("Offer Number:  " + offerNo + "\n")
				.append("Offer Desc:  " + description + "\n")
				.append("Is subscribable:  " + isSubscribable + "\n")
				.append("Is IPPV:  " + isIPPV() + "\n")
				.append("Is OPPV:  " + isOPPV() + "\n")
				.append("Is Free:  " + isFree() + "\n")
				.append(
						"Start Date:  "
								+ new java.util.Date(offerStartDateTime) + "\n")
				.append(
						"Expiry Date:  "
								+ new java.util.Date(offerExpiryDateTime)
								+ "\n");
		return s.toString();
	}

	/**
	 * Application shall call this to initialize the Purchase for the current
	 * offer. Initialization of purchase is success full or not will be notified
	 * through status listener. User has to do subsequent
	 * requestPurchaseOption() and using purchase options offer can be
	 * purchased.
	 *
	 * @throws OIGException -
	 *             If asset object is null.Illegal Use of offersRequest. Offer
	 *             should be requested from Asset class.
	 *
	 */
	public void initializePurchase(StatusListener sListener)
			throws OIGException, MalformedURLException {
		if (asset == null)
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		statusListener = sListener;
		final FECMRequest fecmRequest = new FECMRequest(asset.getProgrammeID(),
				getCASystemId(), offerNo);
		sendRequest(fecmRequest);
	}

	private int getCASystemId() {
		return Environment.getCASystemId();
	}

	int sendRequest(Request request) throws OIGException, MalformedURLException {
		IPManager.getInstance().registerIPResponseListener(oiListener);
		int reqID = -1;
		IPRequest ipRequest = null;
		try {
			final String requestString = addHeaderInformation(request);

			final ServerInfo serverInfo = OIGClient.getInstance().getOIGServerInfo();
			final String url = serverInfo.getURL().toString();

			ipRequest = IPManager.getInstance().createIPRequest(
					IPManager.REQUEST_TYPE_OQTP, requestString,
					serverInfo.getTimeout(), serverInfo.getRetries(), url);
			reqID = ipRequest.send();

		} catch (IPException ipe) {
			throw new OIGException(ipe.getExceptionId());
		}

		return reqID;
	}

	/**
	 *
	 * @param request
	 * @return
	 * @throws OIGException
	 *             if request type is invalid
	 */
	private String addHeaderInformation(Request request) throws OIGException {
		String requestString;
		String classAsciiCharacters;
		String methodAsciiCharacters;
		switch (request.getType()) {
		case OIGConstants.REQUEST_TYPE_CATALOGUE_ID:
			classAsciiCharacters = OIGConstants.CLASS_CATALOGUE;
			methodAsciiCharacters = OIGConstants.METHOD_CATALOGUE_ID;
			break;
		case OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST:
			classAsciiCharacters = OIGConstants.CLASS_CLASSIFICATION;
			methodAsciiCharacters = OIGConstants.METHOD_CLASSIFICATION_GETLIST;
			break;
		case OIGConstants.REQUEST_TYPE_CLASSIFICATION_INFO:
			classAsciiCharacters = OIGConstants.CLASS_CLASSIFICATION;
			methodAsciiCharacters = OIGConstants.METHOD_CLASSIFICATION_GETINFO;
			break;
		case OIGConstants.REQUEST_TYPE_CLASSIFICATION_ATTRIBUTE_LIST:
			classAsciiCharacters = OIGConstants.CLASS_CLASSIFICATION;
			methodAsciiCharacters = OIGConstants.METHOD_CLASSIFICATION_GETATTRIBUTES;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_LIST:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_LIST;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_EXINFO:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_EXTENDEDINFO;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_EXINFO_EX:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_EXTENDEDINFOEX;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_DELINFO:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_DELIVERYINFO;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_DELINFO_EX:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_DELIVERYINFOEX;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_MEDIA_LIST:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_MEDIALIST;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_MEDIA_DESC_LIST:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_MEDIALISTDESC;
			break;
		case OIGConstants.REQUEST_TYPE_PROVIDER_LIST:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_PROVIDERLIST;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_OFFERS;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_FECM_EX:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_FECMEX;
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_FECM:
			classAsciiCharacters = OIGConstants.CLASS_ASSET;
			methodAsciiCharacters = OIGConstants.METHOD_ASSET_FECM;
			break;
		case OIGConstants.REQUEST_TYPE_GROUP_ASSET_LIST:
			classAsciiCharacters = OIGConstants.CLASS_GROUP;
			methodAsciiCharacters = OIGConstants.METHOD_GROUP_ASSETS;
			break;
		case OIGConstants.REQUEST_TYPE_CREDIT_LIST:
			classAsciiCharacters = OIGConstants.CLASS_KEYWORD;
			methodAsciiCharacters = OIGConstants.METHOD_KEYWORD_CREDITLIST;
			break;
		case OIGConstants.REQUEST_TYPE_KEYWORD_LIST:
			classAsciiCharacters = OIGConstants.CLASS_KEYWORD;
			methodAsciiCharacters = OIGConstants.METHOD_KEYWORD_LIST;
			break;
		case OIGConstants.REQUEST_TYPE_MEDIA_EX_LIST:
			classAsciiCharacters = OIGConstants.CLASS_MEDIA_INFORMATION;
			methodAsciiCharacters = OIGConstants.METHOD_MEDIA_LIST_EX;
			break;
		default:
			throw new OIGException(OIGException.INVALID_OIG_REQUEST_TYPE);
		}
		final String s = new String(request.getBytes());
		requestString = OIGConstants.VOD_ROOT + classAsciiCharacters
				+ methodAsciiCharacters + OIGConstants.SEPERATOR + s;

		return requestString;
	}

	class OIGResponceListener implements IPResponseListener {

		public void notifyResponse(int status, IPResponse ipResponse) {
			if (status == IPResponseListener.RESPONSE_STATUS_REPONSE_OK) {
				IPManager.getInstance()
						.deregisterIPResponseListener(oiListener);
				fecm = new FECM(ipResponse.getResponse());
				if (asset != null) {
					asset.setFECM(fecm); //set FECM
				}
				if (statusListener != null) {
					statusListener
							.initialisationStatus(StatusListener.PURCHASE_INITIALISATION_SUCESS);
				}
			} else {
				if (statusListener != null)
					statusListener
							.initialisationStatus(StatusListener.PURCHASE_INITIALISATION_FAILED);
			}
		}

	}

	/**
	 * Purchase options are notified using IVGCaStatusListener. This Listener
	 * should be registered with IVGCaStatus before making this call.
	 *
	 * @throws OIGException
	 *             if asset object is null. Illegal use of offer.Offer should be
	 *             requested through asset.
	 */
	public void requestPurchaseOption() throws OIGException,
			MalformedURLException {
		if (asset == null)
			throw new OIGException(OIGException.INVALID_INPUT_VALUE);
		asset.requestDeliveryInfo(new DeliveryInfoListener());
	}

	class DeliveryInfoListener implements RequestListener {
		public void eventRecieved(ResponseEvent responseEvent) {
			if (responseEvent.getType() == OIGConstants.REQUEST_TYPE_ASSET_DELINFO) {
				final StringBuffer stringBuffer = new StringBuffer();
				if(null != responseEvent)
				{
					final DeliveryInfo deliveryInfo = (DeliveryInfo)responseEvent.getResponse();
					if(null != deliveryInfo)
					  stringBuffer.append(deliveryInfo.getURI());
				}
				stringBuffer.append(FECM_TAG);
				stringBuffer.append(Base64.encode(fecm.getPayLoad()));
//[FEATURE_IVG_START]//
				IVGCaStatus.queryCaStatus(stringBuffer.toString());
//[FEATURE_IVG_END]//
			}
		}
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
