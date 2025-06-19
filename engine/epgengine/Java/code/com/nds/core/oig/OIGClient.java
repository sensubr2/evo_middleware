/* ******************************************************************************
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
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  OIGClient.java       	                  	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with OIG module of vm engine   	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

import java.net.MalformedURLException;

import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.core.ip.IPRequest;
import com.nds.core.ip.IPResponse;
import com.nds.core.ip.IPResponseListener;
import com.nds.core.ip.OCTUpdateListener;
import com.nds.core.ip.ServerInfo;
import com.nds.core.ip.ServerInfoFilter;
import com.nds.core.ip.ServerInfoList;
import com.nds.core.ip.ServerInfoType;
import com.nds.core.oig.asset.AssetList;
import com.nds.core.oig.asset.DeliveryInfo;
import com.nds.core.oig.asset.DeliveryList;
import com.nds.core.oig.asset.ExtendedInfo;
import com.nds.core.oig.asset.ExtendedInfoEx;
import com.nds.core.oig.asset.GroupAssetList;
import com.nds.core.oig.asset.OfferList;
import com.nds.core.oig.asset.ProviderList;
import com.nds.core.oig.catalogue.CatalogueID;
import com.nds.core.oig.classification.ClassificationAttributeList;
import com.nds.core.oig.classification.ClassificationInfo;
import com.nds.core.oig.classification.ClassificationList;
import com.nds.core.oig.credit.CreditList;
import com.nds.core.oig.keyword.KeywordList;
import com.nds.core.oig.media.MediaDescList;
import com.nds.core.oig.media.MediaList;
import com.nds.core.oig.media.MediaListEx;

/**
 * 
 * This class is the main interface for client to get data from OIG server.
 * Client should initialize (call init()) before sending any request. The
 * parameters passed to init method viz language code, count and parental rating
 * will be used as default (if required) for the request objects that will be
 * created. Init() call is synchronous.The sendRequest() of this call is
 * asynchronous.
 * 
 */
public final class OIGClient {

	// Singleton object reference
	private static OIGClient instance;

	// bouquetId - required to send catalogue id request to OIGClient
	private short bouquetId = 0;

	/**
	 * Set bouquet id with OIG client. Bouquet ID required to send catalogue id
	 * request to OIGClient
	 * 
	 * @param bouquetId
	 */
	public void setBouquetId(short bouquetId) {
		this.bouquetId = bouquetId;
	}

	private short subBouquetId = -1;

	/**
	 * Get sub bouquet id from OIG client.
	 * 
	 * @return subBouquetId
	 */
	public short getSubBouquetId() {
		return subBouquetId;
	}

	/**
	 * Set sub bouquet id with OIG client. Sub bouquet ID required to send
	 * catalogue id request to OIGClient
	 * 
	 * @param subBouquetId
	 */
	public void setSubBouquetId(short subBouquetId) {
		this.subBouquetId = subBouquetId;
	}

	ServerListUpdateListener serverListUpdateListener = null;

	private int OCT_STATUS = -1;

	/**
	 * Get bouquet id from OIG client.
	 * 
	 * @return bouquetId
	 */
	public short getBouquetId() {
		return bouquetId;
	}

	/**
	 * <p>
	 * Gets STB version from {@link OIGClient}
	 * </p>
	 * 
	 * @return STBVersion string.
	 */
	public String getSTBVersion() {
		return STBVersion;
	}

	/**
	 * Set STB version string with OIG client.
	 * 
	 * @param version
	 *            STB version string.
	 */

	public void setSTBVersion(String version) {
		STBVersion = version;
	}

	/**
	 * <p>
	 * Gets parental control enabled status.
	 * </p>
	 */
	public boolean isParentalControlEnabled() {
		return parentalControlEnabled;
	}

	// STBVersion - required to send catalogue id request to OIGClient
	private String STBVersion = "1.1.0";

	private int catalogueID = 0;

	// Say whether parental control is enabled/not
	private boolean parentalControlEnabled;

	// STB language code
	private String languageCode = "eng";

	// count - number of items expected in the response
	// private short count;

	private IPManager ipManager;

	ServerInfo serverInfo;

	private RequestorMap requestorMap = RequestorMap.getInstance();

	/**
	 * A protected constructor that will enforce all its sub classes to pass an
	 * singleton object of their implementation.
	 */
	protected OIGClient() {
		ipManager = IPManager.getInstance();
		ipManager.registerIPResponseListener(new OIGResponceListener());

	}

	/**
	 * This method will get the reference to OIGClient. This is a synchronized
	 * call. Internallly this method will be registering the IP response
	 * listener with IPManager at VM engine.
	 */
	public static OIGClient getInstance() {
		if (instance == null) {
			instance = new OIGClient();
		}
		return instance;
	}

	/**
	 * <p>
	 * Gets catalogue ID
	 * <p>
	 * 
	 * @return catalogueID.
	 */
	public int getCatlogueID() {
		return catalogueID;
	}

	/**
	 * This method will initializes the OIG System with catalouge id.
	 * 
	 * @param catalogueID
	 *            .
	 * @throws IllegalArgumentException
	 *             if cataloude id is in nagative range.
	 */
	public void init(int catalogueID) throws IllegalArgumentException {
		if (catalogueID < 0)
		{
			throw new IllegalArgumentException("Invalid catalouge ID");
		}
		setCatalogueID(catalogueID);
	}

	/**
	 * <p>
	 * Sets catalogue ID
	 * </p>
	 * 
	 * @param catalogueID
	 *            .
	 */
	public void setCatalogueID(int catalogueID) {
		this.catalogueID = catalogueID;
	}

	/**
	 * Returns the ISO 639 language code, thas is set to filter the responses
	 * 
	 * @return ISO 639 language code that will be used for filtering the
	 *         response.
	 */
	public String getLanguageCode() {
		return languageCode;
	}

	/**
	 * Sets ISO 639 language code, used to filter the responses to those that
	 * match with this language. Language code will be used by most of the
	 * requests, so set it before sending any request. If not set then deafult
	 * is include all lanaguages.
	 * 
	 * @param languageCode
	 *            ISO 639 language code for filtering the response.
	 */
	public void setLanguageCode(String languageCode) {
		this.languageCode = languageCode;
	}

	/**
	 * Returns the number of items expected in response.
	 * 
	 * @return count
	 */
	/*
	 * public short getCount() { return count; }
	 */

	/**
	 * Sets the number of items expected in response. Count will be used by most
	 * of the requests, so set it before sending any request. If not set then
	 * deafult is 0.<br>
	 * The response may contain fewer items but will not exceed this number. If
	 * set to 0 then the server shall not return more assets than fit in a
	 * single OQTP data block (i.e. maximum returned data shall not exceed the
	 * MTU of the network)
	 * 
	 * @param count
	 *            The number of items expected in response.
	 * @throws OIGException
	 *             Throws exception if the count is greater than 255 or less
	 *             than 0.
	 * 
	 */
	/*
	 * public void setCount(short count) throws OIGException { if (count > 255
	 * || count < 0) { throw new OIGException(OIGException.INVALID_INPUT_VALUE);
	 * } this.count = count; }
	 */

	/**
	 * This method will send the request to OIG Server. This is an asynchronous
	 * call.
	 * 
	 * @param request
	 *            The Request object that contains request data.
	 * @param requestor
	 *            The Requestor object that will be notitified when data/error
	 *            is received from Server.
	 * @return transactionID is a unique request identifier.
	 * @exception MalformedURLException
	 *                If the URL string in server info object is of an protocol.
	 * @exception IllegalArgumentException
	 *                if server information is null or request or requestor
	 *                objects are null.
	 * @throws OIGException
	 *             An exception will be thrown if database is not initialized or
	 *             request type is invalid or send request to OIG server fails .
	 */
	public int sendRequest(Request request, RequestListener requestor)
			throws MalformedURLException, OIGException {
		int transactionID = -1;
		IPRequest ipRequest = null; /*
									 * iprequest has to be global inorder to //
									 * take care for cancel request
									 */

		if (request == null || requestor == null)
		{
			throw new IllegalArgumentException("Input parameters are Null");
		}
		if (serverInfo == null) {
			throw new IllegalArgumentException("Server Information is Null");
		}

		try {
			final String requestString = addHeaderInformation(request);

			final String url = serverInfo.getURL().toString();

			ipRequest = ipManager.createIPRequest(IPManager.REQUEST_TYPE_OQTP,
					requestString, serverInfo.getTimeout(),
					serverInfo.getRetries(), url);
			transactionID = ipRequest.send();

			requestorMap.storeRequestor(transactionID, new OIGRequestTrackInfo(
					new IPRequestor(requestor, request.getType()), ipRequest));

		} catch (IPException e) {
			e.printStackTrace();
			throw new OIGException(e.getExceptionId());
		}
		return transactionID;
	}

	/**
	 * This method will cancel the request sent OIG Server. This is an
	 * synchronous call.
	 * 
	 * @param transactionID
	 * @return boolean denote cancel request is sucessful or not.
	 * @exception IllegalArgumentException
	 *                if paased transaction id or rquest id is in nagative
	 *                range.
	 * @throws OIGException
	 *             An exception will be thrown if cancel OIG request fails.
	 */
	public boolean cancelRequest(int transactionID) throws OIGException {

		boolean cancelSucess = false;
		if (transactionID < 0)
		{
			throw new IllegalArgumentException("Invalid Transaction ID ");
		}

		final IPRequest ipRequest = requestorMap.getIPRequest(transactionID);

		if (ipRequest != null) {

			try {
				ipRequest.cancel();
			} catch (IPException e) {
				throw new OIGException(e.getExceptionId());
			}
			/*
			 * On sucessful cancelation of request remove the requestor object
			 * from hash table
			 */
			requestorMap.removeRequestor(transactionID);
			cancelSucess = true;
		}
		return cancelSucess;
	}

	static int count = 0;

	/**
	 * Adds the header information.
	 * 
	 * @param request
	 *            the request
	 * 
	 * @return the string
	 * 
	 * @throws OIGException
	 *             the OIG exception if request type is wrong or request bytes
	 *             are not proper.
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
			count++;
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
		case OIGConstants.REQUEST_TYPE_OIG_SERVER_PING:
			classAsciiCharacters = OIGConstants.CLASS_PING;
			methodAsciiCharacters = OIGConstants.METHOD_IS_ALIVE;
			break;
		default:
			throw new OIGException(OIGException.INVALID_OIG_REQUEST_TYPE);
		}
		requestString = OIGConstants.VOD_ROOT + classAsciiCharacters
				+ methodAsciiCharacters + OIGConstants.SEPERATOR
				+ new String(request.getBytes());

		return requestString;
	}

	/**
	 * Gives Server info set by user. If there is any request sent after setting
	 * serverInfo, User has to take care that before getting response serverInfo
	 * should not be changed. Ideally set should happen after completion of all
	 * requests
	 * 
	 * @return serverInfo object {@link ServerInfo}
	 */
	public ServerInfo getOIGServerInfo() {
		return serverInfo;
	}

	/**
	 * Sets OIG server information with OIG client.
	 * 
	 * @param serverInfo
	 *            {@link ServerInfo}
	 */
	public void setOIGServerInfo(ServerInfo serverInfo) {
		this.serverInfo = serverInfo;
	}

	private Response createResoponse(byte[] responseBytes, int type) {
		Response response = null;
		switch (type) {
		case OIGConstants.REQUEST_TYPE_CATALOGUE_ID:
			response = new CatalogueID(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_CLASSIFICATION_LIST:
			response = new ClassificationList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_CLASSIFICATION_ATTRIBUTE_LIST:
			response = new ClassificationAttributeList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_LIST:
			response = new AssetList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_CLASSIFICATION_INFO:
			response = new ClassificationInfo(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_EXINFO:
			response = new ExtendedInfo(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_EXINFO_EX:
			response = new ExtendedInfoEx(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_DELINFO:
			final DeliveryList deliveryList = new DeliveryList(responseBytes);
			try {
				if (deliveryList.size() > 0)
				{
					response = (DeliveryInfo) deliveryList.elements.elementAt(0);					
				}
			} catch (Exception e) {
				// TODO: handle exception
			}
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_DELINFO_EX:
			response = new GroupAssetList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_MEDIA_LIST:
			response = new MediaList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_MEDIA_DESC_LIST:
			response = new MediaDescList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_PROVIDER_LIST:
			response = new ProviderList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_OFFER_LIST:
			response = new OfferList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_FECM:
			// response = new FECM(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_ASSET_FECM_EX:
			// response = new FECMList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_GROUP_ASSET_LIST:
			response = new GroupAssetList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_CREDIT_LIST:
			response = new CreditList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_KEYWORD_LIST:
			response = new KeywordList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_MEDIA_LIST:
			response = new MediaList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_MEDIA_DESC_LIST:
			response = new MediaDescList(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_MEDIA_EX_LIST:
			response = new MediaListEx(responseBytes);
			break;
		case OIGConstants.REQUEST_TYPE_OIG_SERVER_PING:
			response = new Ping(responseBytes);
			break;
		default:
			break;
		}
		return response;
	}

	/**
	 * Below class implement IPResponseListener of IPmanager. The response will
	 * notify to the IPResponseListener from VM engine and the OIG response
	 * listener will parsing the response and will create required response
	 * object. the same will e notify to application.
	 * 
	 */
	class OIGResponceListener implements IPResponseListener {

		public void notifyResponse(int status, IPResponse ipResponse) {
			final IPRequestor ipRequestor = requestorMap
					.getRequestor(ipResponse.getRequestID());
			/* Rmove the requestor object from hash table on OIG response */
			requestorMap.removeRequestor(ipResponse.getRequestID());

			if (ipRequestor == null) {
				return;
			}

			final ResponseEventImpl responseEvent = new ResponseEventImpl();
			responseEvent.setStatus(status);
			responseEvent.setID(ipResponse.getRequestID());
			responseEvent.setType(ipRequestor.getRequestType());

			if (status == IPResponseListener.RESPONSE_STATUS_REPONSE_OK) {
				final Response response = createResoponse(
						ipResponse.getResponse(), ipRequestor.getRequestType());
				responseEvent.setResponse(response);
			} else {
				responseEvent.setResponse(null);
			}

			ipRequestor.getRequestListener().eventRecieved(responseEvent);
		}
	}

	class OCTListener implements OCTUpdateListener {

		public void notifyStatus(int status) {
			OCT_STATUS = status;
			if (OCT_STATUS == OCTUpdateListener.NEW_OCT_ACQUIRED) {
				serverListUpdateListener
						.listUpdated(OIGConstants.SERVER_LIST_ACQUIRED);
			} else {
				serverListUpdateListener
						.listUpdated(OIGConstants.SERVER_LIST_NOT_ACQUIRED);
			}
		}
	}

	public void registerServerListUpdateListener(
			ServerListUpdateListener listener) {
		this.serverListUpdateListener = listener;

		final OCTListener octListener = new OCTListener();
		/* Register OCT update listener for server information list */
		IPManager.getInstance().registerOCTUpdateListener(octListener);
		octListener.notifyStatus(OCTUpdateListener.NEW_OCT_ACQUIRED);
	}

	/**
	 * Method returns the List of avaible OIG server information. Application
	 * can select a server and can set with OIGClient for request/response.
	 * 
	 * @return {@link ServerInfoList}
	 */

	public ServerInfoList getServerInfoList() {
		if (OCT_STATUS == OCTUpdateListener.NEW_OCT_ACQUIRED) {
			try {
				final ServerInfoFilter filter = ServerInfoFilter
						.getServerInfoFilter();
				filter.setServerInfoType(ServerInfoType.OIG_OQTP_SERVER_INFO);

				return IPManager.getInstance().getServerInfoList(filter);
			} catch (IPException e) {
				return null;
			}
		}
		return null;
	}

	int pingRequest(ServerInfo serverInfo, Request request,
			RequestListener requestListener) throws OIGException,
			MalformedURLException {
		final PingRequest pingRequest = new PingRequest(new byte[] { 'a', 'b',
				'c' });
		return sendRequest(pingRequest, requestListener);
	}

	/*
	 * Below class will hold the IPRequest and requestor object together in hash
	 * map
	 */
	class OIGRequestTrackInfo {
		private IPRequestor requestorObj = null;

		private IPRequest ipRequest = null;

		public OIGRequestTrackInfo(IPRequestor requestor, IPRequest request) {
			this.requestorObj = requestor;
			this.ipRequest = request;
		}

		public IPRequestor getIPRequestor() {
			return requestorObj;
		}

		public IPRequest getIPRequest() {
			return ipRequest;
		}
	}
}

//[FEATURE_IP_OIG_CLIENT_END]//
