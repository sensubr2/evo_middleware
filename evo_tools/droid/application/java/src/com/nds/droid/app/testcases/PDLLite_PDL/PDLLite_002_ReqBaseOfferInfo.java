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
 * 	 File Name			:	 PDLLite_002_ReqBaseOfferPropOfferId.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Feb 25, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite_PDL;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.BaseOffer;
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
 * Title: Test to perform metadata request for offerID for one PDL asset 
 * (store offerID info in global to be used in further tests)
 *		
 * validation: 1) metadata request send should be success 
 * 2) metadata response should come 
 * 3) in metadata response, metadata request status should be SUCCESS
 * 4) offerID should be valid(non zero) 
 * 5) metadata request destroy should success
 *
 */

public class PDLLite_002_ReqBaseOfferInfo extends TestCase implements
		MetadataRequestListener {

	private String TN = "PDLLite_002_ReqBaseOfferInfo, ";
	
	private MetadataManager manager;	
	private RequestInfo requestInfo;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MetadataDescriptor metadataDescriptor;
	public long offerId;
	private Hashtable hashtable;
	private EventLocator eventLocator;
	
	private boolean initFlag = false;
	private boolean resultsAvailable = false;
	
	private boolean mdReqSend = false;
	private boolean mdResponseGot = false;
	private boolean mdRequestStatus = false;
	private boolean mdReqDestroy = false;
	public static boolean globalOfferIdAvailable = false;
	public static long globalOfferId = 0;
	
	public long[] offerIdList = new long[12];
	private boolean fetchOfferList = false;
	private EventLocator[] eventLocatorList = new EventLocator[12];
	private int offerIdCount = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		IPEvent locIPEvent;
		
		TestLog.info(TN + "init start");		
		
		resultsAvailable = PDLLite_001_PerformSearchToListPdlAssets.gsaResultsAvailable;
		locIPEvent = PDLLite_001_PerformSearchToListPdlAssets.globalPdlIPEvent[4]; // has free asset, assuming HE is fixed 		
		eventLocator = locIPEvent.getEventLocator();
		
		TestLog.info(TN + "init resultsAvailable: " + resultsAvailable);
		TestLog.info(TN + "init event name: " + locIPEvent.getEventName());
		TestLog.info(TN + "init eventLocator: " + eventLocator);
		if ((resultsAvailable == true) && (eventLocator != null)) {
			initFlag = getOfferID(eventLocator);
		}

		TestLog.info(TN + "init end");
		return initFlag;
	}

	public boolean getOfferID(EventLocator eventLocator)
	{
		TestLog.info(TN + "getOfferID");
		cleanup();
		
		if (eventLocator != null)	{
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			int[] paramArr = new int[1];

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

			TestLog.debug(TN + "all the filter is set hashtable size = "
					+ hashtable.size());
			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
					hashtable);

			try {
				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;

				paramBag = manager.createParamBag(paramArr);
				TestLog.debug(TN + "paramBag is got and paraambag = "
						+ paramBag.toString());
				metadataRequest = manager.createMetadataRequest(
						requestInfo, paramBag);
				metadataRequest.registerMetadataRequestListener(this);
				TestLog.debug(TN + "metadataRequest.send called");
				metadataRequest.send();
				mdReqSend = true;
				/*
				 * waiting here for the metadata response
				 */
				stall(PDLLite_PDLSuite.WAIT_TIME_6_SEC);
			} catch (IllegalArgumentException e) {
				TestLog.debug(TN + " IllegalArgumentException "
						+ e.getMessage());
			} catch (MetadataException e) {
				TestLog.debug(TN + " MetadataException " + e.getMessage());
			}
			
			initFlag = true;

		} else {
			TestLog.debug(TN + "search results are not available or event locatore or event name is null !!!!");
		}

		TestLog.info(TN + "init end");
		return initFlag;
	}

	public boolean setOfferList(IPEvent[] ipEventList)	{
		if (ipEventList != null)	{
			for (int i = 0; i < 12; i++)	{
				eventLocatorList[i] = ipEventList[PDLLite_PDLSuite.multiBookingIndices[i]].getEventLocator();
			}
			fetchOfferList = true;
			return true;
		} else	{
			return false;
		}
	}
	
	public void cleanup()	{
		TestLog.info(TN + "cleanup start");

		if (metadataRequest != null) {
			try {
				metadataRequest.destroy();
			} catch (MetadataException e) {
				TestLog.debug(TN + "execute MetadataException while destroy, " + e.getMessage());
				e.printStackTrace();
			}
			mdReqDestroy = true;
		}
		
		if (paramBag != null) {
			TestLog.debug(TN + "execute parambag destroy called");
			paramBag.destroy();
		}
		
		manager = null;
		metadataRequest = null;
		requestInfo = null;
		hashtable = null;
		paramBag = null;
			
		TestLog.debug(TN + "execute mdReqSend: " + mdReqSend);
		TestLog.debug(TN + "execute mdResponseGot: " + mdResponseGot);
		TestLog.debug(TN + "execute mdRequestStatus: " + mdRequestStatus);
		TestLog.debug(TN + "execute globalOfferIdAvailable: " + globalOfferIdAvailable);
		TestLog.debug(TN + "execute offerId: " + offerId + ", globalOfferId: " + globalOfferId);
		TestLog.debug(TN + "execute mdReqDestroy: " + mdReqDestroy);
	}
	
	public void execute() {
		TestLog.info(TN + "execute start");
		cleanup();

		if((mdReqSend == true) && 
				(mdResponseGot == true) && 
				(mdRequestStatus == true) &&
				(globalOfferIdAvailable == true) && 
				(offerId != 0) && 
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
		BaseOffer baseOffer = null;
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
									baseOffer = (BaseOffer) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
									offerIdList[offerIdCount] = offerId = baseOffer.getOfferId();

									TestLog.debug(TN + "offerId = " + offerId);
									if ((offerId != 0)) {
										globalOfferIdAvailable = true;
										globalOfferId = offerId;
									}

									if (fetchOfferList == true)	{
										offerIdCount++;
										getOfferID(eventLocatorList[offerIdCount]);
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
