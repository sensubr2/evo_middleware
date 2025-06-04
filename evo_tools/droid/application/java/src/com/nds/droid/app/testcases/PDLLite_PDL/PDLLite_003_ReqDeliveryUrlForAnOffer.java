/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDLLite_003_ReqDeliveryUrlForAnOffer.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite_PDL;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.ContentDelivery;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.IPEvent;

/**
 * Title: Test to perform metadata request for delivery URI for an asset with offerID 
 * (store delivery URI info in global to be used in further tests)
 *		
 * validation: 1) metadata request send should be success 
 * 2) metadata response should come 
 * 3) in metadata response, metadata request status should be SUCCESS 
 * 4) deluvery uri should be valid one(non null)
 * 5) metadata request destroy should be success
 *
 */

public class PDLLite_003_ReqDeliveryUrlForAnOffer extends TestCase implements
		MetadataRequestListener {

	private String TN = "PDLLite_003_ReqDeliveryUrlForAnOffer, ";
	
	private MetadataManager manager;
	private RequestInfo requestInfo1;
	private ParamBag paramBag1;
	private MetadataRequest metadataRequest1;
	private MetadataDescriptor metadataDescriptor;
	
	private long offerId;
	private Hashtable hashtable;
	private EventLocator eventLocator;
	
	private boolean mdReqSend;
	private boolean mdResponseGot;
	private boolean mdRequestStatus = false;
	private boolean mdReqDestroy;

	boolean offerIdFlag = false;
	private ContentDelivery deliveryList;
	private boolean initFlag = false;
	private boolean resultsAvailable = false;
	private boolean offerIdAvailable = false;
	public static String deliveryUri;
	public static String globalDeliveryUri;
	public static boolean globalDeliveryUriAvailable = false;
	private IPEvent locIPEvent;
	
	public String[] uriList = new String[12];
	private boolean fetchUriList = false;
	private EventLocator[] eventLocatorList = new EventLocator[12];
	private int uriCount = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(TN + "init start");
					
		locIPEvent = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[4];
		eventLocator = locIPEvent.getEventLocator();

		resultsAvailable = PDLLite_001_PerformSearchToListPdlAssets.gsaResultsAvailable;
		offerIdAvailable = PDLLite_002_ReqBaseOfferInfo.globalOfferIdAvailable;
		offerId = PDLLite_002_ReqBaseOfferInfo.globalOfferId;
		
		if ((resultsAvailable == true) && (eventLocator != null) && (offerIdAvailable == true) && (offerId != 0)) {
			initFlag = getURI(eventLocator, offerId);
		}
		
		TestLog.info(TN + "init end");
		return initFlag;
	}

	public boolean setOfferList(IPEvent[] ipEventList) {
		if (ipEventList != null)	{
			for (int i = 0; i < 12; i++)	{
				eventLocatorList[i] = ipEventList[PDLLite_PDLSuite.multiBookingIndices[i]].getEventLocator();
			}
			
			fetchUriList = true;
			return true;
		} else	{
			return false;
		}
	}

	public boolean getURI(EventLocator eventLocator, long offerId) {
		cleanup();
		TestLog.info(TN + "init start");
							
		TestLog.info(TN + "init resultsAvailable: " + resultsAvailable);
		TestLog.info(TN + "init eventLocator: " + eventLocator);
		TestLog.info(TN + "init offerIdAvailable: " + offerIdAvailable);
		TestLog.info(TN + "init offerId: " + offerId);

		if ((eventLocator != null) && (offerId != 0)) {

			manager = MetadataManager.getInstance();
			requestInfo1 = manager.createRequestInfo();
			int[] paramArr1 = new int[1];

			TestLog
					.debug(TN + "eventLocator.getType: "
							+ eventLocator.getType());
			hashtable = new Hashtable();

			TestLog.debug(TN + "catalogueID = "
					+ PDLLite_PDLSuite.catalogueID + " regionID = "
					+ PDLLite_PDLSuite.regionID + " currency = "
					+ PDLLite_PDLSuite.currency + " ca_system_id = "
					+ PDLLite_PDLSuite.caSystemID + " eventLocator = "
					+ eventLocator);

			hashtable.put(
					new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLLite_PDLSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLLite_PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLLite_PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLLite_PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					eventLocator);
			hashtable.put(new Integer(MetadataFilterTypes.OFFER_ID), new Long(
					offerId));
			try {
				requestInfo1
						.setRequestData(RequestInfo.CONTENT_DELIVERY, hashtable);
			} catch (IllegalArgumentException e) {
				TestLog.debug(TN + " IllegalArgumentException " + e.getMessage());
				e.printStackTrace();
			}

			try {
				paramArr1[0] = MetadataPropertyType.PROPERTY_CONTENT_URI;
				
				paramBag1 = manager.createParamBag(paramArr1);
				TestLog.debug(TN + "paramBag is got and paraambag = "
						+ paramBag1.toString());
				
				metadataRequest1 = manager.createMetadataRequest(requestInfo1,
						paramBag1);
				
				metadataRequest1.registerMetadataRequestListener(this);
				TestLog.debug(TN + "metadataRequest1.send() called");
				metadataRequest1.send();
				
				mdReqSend = true;

				stall(PDLLite_PDLSuite.WAIT_TIME_6_SEC);
			} catch (IllegalArgumentException e) {
				TestLog.debug(TN + " IllegalArgumentException " + e.getMessage());
			} catch (MetadataException e) {
				TestLog.debug(TN + " MetadataException " + e.getMessage());
			}			
				
			initFlag = true;

		} else {
			TestLog.debug(TN + "search results are not available or event locatore is null or offer is zero !!!!");
		}

		TestLog.info(TN + "init end");
		return initFlag;
	}
	
	public void cleanup()	{
		TestLog.info(TN + "cleanup start");

		if (metadataRequest1 != null) {
			try {
				metadataRequest1.destroy();
			} catch (MetadataException e) {
				TestLog.debug(TN + "execute MetadataException while destroy, " + e.getMessage());
				e.printStackTrace();
			}
			mdReqDestroy = true;
		}
		
		if (paramBag1 != null) {
			TestLog.debug(TN + "execute parambag1 destroy called");
			paramBag1.destroy();
		}

		manager = null;
		metadataRequest1 = null;
		requestInfo1 = null;
		hashtable = null;
		paramBag1 = null;
		
		TestLog.debug(TN + "execute mdReqSend: " + mdReqSend);
		TestLog.debug(TN + "execute mdResponseGot: " + mdResponseGot);
		TestLog.debug(TN + "execute mdRequestStatus: " + mdRequestStatus);
		TestLog.debug(TN + "execute globalDeliveryUriAvailable: " + globalDeliveryUriAvailable);
		TestLog.debug(TN + "execute deliveryUri: " + deliveryUri);
		TestLog.debug(TN + "execute globalDeliveryUri: " + globalDeliveryUri);
		TestLog.debug(TN + "execute mdReqDestroy: " + mdReqDestroy);		
	}
	
	public void execute() {
		TestLog.info(TN + "execute start");

		cleanup();
		if((mdReqSend == true) && 
				(mdResponseGot == true) && 
				(mdRequestStatus == true) && 
				(globalDeliveryUriAvailable == true) && 
				(globalDeliveryUri != null) &&
				(mdReqDestroy == true)){
			TestLog.debug(TN + "PASSED");
			setResult(PASS);
		}else{
			TestLog.debug(TN + "FAILED");
			setResult(FAIL);
		}		
		
		TestLog.info(TN + "execute end");
	}

	public void unInit() {
		TestLog.info(TN + "unInit start");

		TestLog.info(TN + "unInit end");
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;
		mdResponseGot = true;

		stall(PDLLite_PDLSuite.WAIT_TIME_0_SEC);
		TestLog.info(TN + "notifyMetadataResponse start");
		TestLog.debug(TN + "notifyMetadataResponse: statusEvent: "
				+ statusEvent);

		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
			TestLog.debug(TN + "notifyMetadataResponse: reqStatus: "
					+ reqStatus);
			if (reqStatus != null) {
				TestLog.debug(TN
						+ " notifyMetadataResponse(): reqStatus.getStatus(): "
						+ reqStatus.getStatus());
				switch (reqStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					mdRequestStatus = true;
					// Get the metadatadescriptor list.
					mdList = statusEvent.getDescriptorList();
					if (mdList != null) {
						TestLog.debug(TN
								+ " notifyMetadataResponse(): mdList.Size: "
								+ mdList.size());
						if (mdList.size() > 0) {
							metadataDescriptor = (MetadataDescriptor) mdList
									.elementAt(0);
							try {
									deliveryList = (ContentDelivery) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);

									if (deliveryList != null) {
										TestLog
												.debug(TN
														+ "deliveryList.getDeliveryType: "
														+ deliveryList
																.getDeliveryType());
										TestLog.debug(TN
												+ " deliveryList getUri"
												+ deliveryList.getUri());
										uriList[uriCount] = deliveryUri = deliveryList.getUri();
										globalDeliveryUriAvailable = true;
										globalDeliveryUri = deliveryUri;
									} else {
										TestLog.debug(TN
												+ "deliveryList is null !!!!");
									}

									if (fetchUriList == true)	{
										uriCount++;
										getURI(eventLocatorList[uriCount], PDLLite_005_GetMultipleOfferID.offerID.offerIdList[uriCount]);
									}
							} catch (IllegalArgumentException e) {
								TestLog.debug(TN + "IllegalArgumentException "
										+ e.getMessage());
							} catch (MetadataException e) {
								TestLog.debug(TN + "MetadataException "
										+ e.getMessageId());
							}
						} 
					}else {
						TestLog.debug(TN + "mdList is null !!!!");
					}
						
					break;
				case MetadataRequestStatus.FAILURE:
					TestLog
							.debug(TN
									+ "notifyMetadataResponse FAILURE mdReqSt.getStatus: "
									+ reqStatus.getStatus());
					break;
				case MetadataRequestStatus.PARTIAL:
					TestLog
							.debug(TN
									+ "notifyMetadataResponse PARTIAL mdReqSt.getStatus: "
									+ reqStatus.getStatus());
					break;
				case MetadataRequestStatus.TIMEDOUT:
					TestLog
							.debug(TN
									+ "notifyMetadataResponse TIMEDOUT mdReqSt.getStatus: "
									+ reqStatus.getStatus());
					break;
				default:
					TestLog
							.debug(TN
									+ "notifyMetadataResponse !!! default mdReqSt.getStatus: "
									+ reqStatus.getStatus());
					break;
				}
			} else {
				TestLog.debug(TN + "reqStatus is null");
			}
		} else {
			TestLog.debug(TN + "statusEvent is null");
		}
		TestLog.debug(TN + "notifyMetadataResponse end");
	}

}