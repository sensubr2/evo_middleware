package com.nds.droid.app.testcases.Astro5C;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.Credit;
import com.nds.epg.metadata.Media;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

public class RMDTestCaseCreditMediaList extends TestCase {

	 MetadataManager metadataManager;
	 RequestInfo requestInfo;
	 Hashtable hashtable;
	 MetadataRequest metadataRequest;
	 ParamBag paramBag;
	
	 MetadataRequestListenerImpl listener = new MetadataRequestListenerImpl();
	 
	String contentid ;
	String contentInstanceid;
	
	int[] paramArr = new int[1];
	
	MetadataDescriptor metadataDescriptor = null;
	MetadataList creditList = null;
	TestCaseParam tcp;
	Credit credit = null;
	MetadataResponseEvent metadataResponseEvent;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		
		System.out.println("[RMDTestCaseCreditMediaList][init()]Inside Init()");
		try {
			tcp = param;
	
			TestLog.info("[RMDTestCaseCreditMediaList][init()] Get inputs");
			contentid = ParameterExtractor.getStringParamValue(tcp, "ContentId");
			contentInstanceid = ParameterExtractor.getStringParamValue(tcp, "ContentInstanceId");
			
			TestLog.info("[RMDTestCaseCreditMediaList][init()] Get metadataManager");
			metadataManager = MetadataManager.getInstance();
			
			TestLog.info("[RMDTestCaseCreditMediaList][init()]Create requestInfo");
			requestInfo = metadataManager.createRequestInfo();

			TestLog.info("[RMDTestCaseCreditMediaList][init()]Create hashtable");
			hashtable = new Hashtable();
			

			if (Astro5CSuite.EVENT_LOCATOR != null) {
				hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
						Astro5CSuite.EVENT_LOCATOR);
			} else {
				TestLog.info("testcase fail ");
				return false;
			}
			
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID), new String(Astro5CSuite.REGIONID));//regionid
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),new String(Astro5CSuite.CATALOGUEID_STRING));//catalogid

			TestLog.info("[RMDTestCaseCreditMediaList][init()]Create parambag");
			
			paramArr[0] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramBag = metadataManager.createParamBag(paramArr);

			TestLog.info("[RMDTestCaseCreditMediaList][init()]set requestInfo");
			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			
			TestLog.info("[RMDTestCaseCreditMediaList][init()] create metadataRequest");
			metadataRequest = metadataManager.createMetadataRequest(requestInfo,paramBag);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.info("[RMDTestCaseCreditMediaList][init()]IllegalArgumentException " + e.getMessage());
			status = false;
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseCreditMediaList][init()]MetadataException " + e.getMessage());
			status = false;
		}
		
		TestLog.info("[RMDTestCaseCreditMediaList][init()]Exit from Init()");
		
		return status;
	}

	public void execute() {

		TestLog.info("[RMDTestCaseCreditMediaList][execute()]Inside execute()");
		try {
			TestLog.info("[RMDTestCaseCreditMediaList][execute()] RegisterMetadataRequestListener");
			metadataRequest.registerMetadataRequestListener(listener);
			
			TestLog.info("[RMDTestCaseCreditMediaList][execute()] Send metadataRequest");
			metadataRequest.send();
			
			TestLog.info("[RMDTestCaseCreditMediaList][execute()] Wait for response");
			stall(Astro5CSuite.RMD_REQUEST_STALL_TIME);
		
		} catch (IllegalArgumentException e) {
			TestLog.info("[RMDTestCaseCreditMediaList][execute()]IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseCreditMediaList][execute()]MetadataException " + e.getMessageId());
		}
		
		TestLog.info("[RMDTestCaseCreditMediaList][execute()]Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[RMDTestCaseCreditMediaList][unInit()]Inside unInit()");
		try {
			TestLog.info("[RMDTestCaseCreditMediaList][unInit()] destroy metadataRequest");
			if (metadataRequest != null)
				metadataRequest.destroy();
			TestLog.info("[RMDTestCaseCreditMediaList][unInit()] destroy metadataResponse");
			if (metadataResponseEvent != null)
				metadataResponseEvent.destroy();

			metadataManager = null;
			requestInfo = null;
			hashtable = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponseEvent = null;
			credit = null;
			System.gc();
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseCreditMediaList][]MetadataException " + e.getMessageId());
		}
		
		TestLog.info("[RMDTestCaseCreditMediaList][unInit()]Exit from unInit()");
	}
	
	public class MetadataRequestListenerImpl implements MetadataRequestListener{

		public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
			TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Inside notifyMetadataResponse()");
			
			int index = 0;
			MetadataRequestStatus metadataRequestStatus = null;
			MetadataDescriptorList metadataDescriptorList = null;

			
			metadataResponseEvent = statusEvent;

			if (statusEvent != null) {
				TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Get metadataRequestStatus");
				metadataRequestStatus = statusEvent.getRequestStatus();
			}

			if (metadataRequestStatus != null) {
				switch (metadataRequestStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] In status SUCCESS");
					
					TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get metadataDescriptorList");
					metadataDescriptorList = statusEvent.getDescriptorList();

					if (metadataDescriptorList != null) {
					
						if (metadataDescriptorList.size() > 0) {
						
							TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Get metadataDescriptor ");
							while(index < metadataDescriptorList.size()){
								
								metadataDescriptor = (MetadataDescriptor) metadataDescriptorList.elementAt(index);

								try {
									
									TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get credit");
									creditList = (MetadataList) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_CREDIT_LIST);
									TestLog.info("Classification Media Details: ");
									if (creditList != null) {
										
										setResult(PASS);
										printCreditMedia(creditList);
										
									}else {
										setResult(FAIL);
										
										break;
									}										
									
								} catch (IllegalArgumentException e) {
									setResult(FAIL);
									break;
								} catch (MetadataException e) {
									setResult(FAIL);
									TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]MetadataException "+ e.getMessageId());
									break;
									
								}
								
								index++;
							}
							
						}
					}
					break;
				case MetadataRequestStatus.TIMEDOUT:
					TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Ss tatus Timedout");
					setResult(FAIL);
					break;
				case MetadataRequestStatus.PARTIAL:
					TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Status partial");
					setResult(FAIL);
					break;
				case MetadataRequestStatus.FAILURE:
					TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] Status failure");
					setResult(FAIL);
					break;
				}
			}
			
			stall(Astro5CSuite.CLEAR_STALL_TIME);
			
			TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Exit from notifyMetadataResponse()");
		}
		
	}
	
	public void printCreditMedia(MetadataList metadataList){
		TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Inside printCreditMedia()");
		
		Credit c = null;
		MetadataList mediaList = null;
		Media media = null;
		
		if(metadataList != null){
			TestLog.info("Credit List Size : "+metadataList.size());
			if(metadataList.size() > 0){
				
				for(int i = 0; i < metadataList.size(); i++){
					
					c = (Credit)metadataList.get(i);
					
					if( c != null){
						
						TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Credit Type : "+c.getType());
						TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Credit OrganisationName : "+c.getOrganisationName());
						TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Credit PersonFamilyName : "+c.getPersonFamilyName());
						TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Credit PersonGivenName : "+c.getPersonGivenName());
						TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Credit PersonTitle : "+c.getPersonTitle());
						
						try {
							mediaList = c.getMediaList();
						} catch (MetadataException e) {
							TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Exception : " +e.getMessage());
						}
						
						if (mediaList != null) {
							TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] MediaListSize: " + mediaList.size());
							if (mediaList.size() > 0) {
								for (int count = 0; count < mediaList.size(); count++) {
									TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Media Item[" + count + "]--->");
									
									media = (Media)mediaList.get(count);
									
									if (media != null) {
										TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] MediaUri: " + media.getUri());
										TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] MediaType: " + media.getType());
									}
								}
							}
						}
					}
					
				}
			}
			
		}	
		
		
		
		TestLog.info("[RMDTestCaseCreditMediaList][printCreditMedia()] Exit from printCreditMedia()");
		
	}
}
