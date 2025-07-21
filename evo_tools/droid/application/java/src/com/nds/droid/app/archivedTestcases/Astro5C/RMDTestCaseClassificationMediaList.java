package com.nds.droid.app.testcases.Astro5C;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.SortCriteria;
import com.nds.epg.metadata.Classification;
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
import com.nds.epg.metadata.MetadataSortCriteria;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

public class RMDTestCaseClassificationMediaList extends TestCase {

	 MetadataManager metadataManager;
	 RequestInfo requestInfo;
	 Hashtable hashtable;
	 MetadataRequest metadataRequest;
	 ParamBag paramBag;
	
	 MetadataRequestListenerImpl listener = new MetadataRequestListenerImpl();

	String contentid ;
	String contentInstanceid;
	
	int[] paramArr = new int[1];
	
	MetadataDescriptor metadataDescriptor;
	TestCaseParam tcp;
	Classification  classification = null;
	MetadataResponseEvent metadataResponseEvent;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		
		TestLog.info("[RMDTestCaseClassificationMediaList][init()]Inside Init()");
		try {
			tcp = param;
	
			TestLog.info("[RMDTestCaseClassificationMediaList][init()] Get inputs");
			contentid = ParameterExtractor.getStringParamValue(tcp, "ContentId");
			contentInstanceid = ParameterExtractor.getStringParamValue(tcp, "ContentInstanceId");
			
			TestLog.info("[RMDTestCaseClassificationMediaList][init()] Get metadataManager");
			metadataManager = MetadataManager.getInstance();
			
			TestLog.info("[RMDTestCaseClassificationMediaList][init()]Create requestInfo");
			requestInfo = metadataManager.createRequestInfo();

			TestLog.info("[RMDTestCaseClassificationMediaList][init()]Create hashtable");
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
			hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_KEY), new String("urn:nnds:Metro:metadata:Bharti:pdlCS:3"));
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS), new Integer(0));
			
			//hashtable.put(new Integer(MetadataFilterTypes.CONTENT_ID), new String("programid://34024"));//contentid
			//hashtable.put(new Integer(MetadataFilterTypes.CONTENT_INSTANCE_ID),new String("programid://34024"));//contentinstanceid
			//hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID), new Long(Astro5CSuite.CASYSTEMID));//casystemid
			
			
			TestLog.info("[RMDTestCaseClassificationMediaList][init()]Create parambag");
			
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramBag = metadataManager.createParamBag(paramArr);

			TestLog.info("[RMDTestCaseClassificationMediaList][init()]set requestInfo");
			requestInfo.setRequestData(RequestInfo.CLASSIFICATION_DETAIL, hashtable);
			
			MetadataSortCriteria sortCriteria = new MetadataSortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_NONE);
			sortCriteria
					.setType(MetadataSortCriteria.SORT_TYPE_EXPIRY_DATE_TIME);
			requestInfo.setSortCriteria(sortCriteria);

			TestLog
					.info("[RMDTestCaseClassificationMediaList][init()] create metadataRequest");
			metadataRequest = metadataManager.createMetadataRequest(
					requestInfo, paramBag);

			status = true;					
			
		} catch (IllegalArgumentException e) {
			TestLog.info("[RMDTestCaseClassificationMediaList][init()]IllegalArgumentException " + e.getMessage());
			status = false;
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseClassificationMediaList][init()]MetadataException " + e.getMessage());
			status = false;
		}
		
		TestLog.info("[RMDTestCaseClassificationMediaList][init()]Exit from Init()");
		
		return status;
	}

	public void execute() {

		TestLog.info("[RMDTestCaseClassificationMediaList][execute()]Inside execute()");
		try {
			TestLog.info("[RMDTestCaseClassificationMediaList][execute()] RegisterMetadataRequestListener");
			metadataRequest.registerMetadataRequestListener(listener);
			
			TestLog.info("[RMDTestCaseClassificationMediaList][execute()] Send metadataRequest");
			metadataRequest.send();
			
			TestLog.info("[RMDTestCaseClassificationMediaList][execute()] Wait for response");
			stall(Astro5CSuite.RMD_REQUEST_STALL_TIME);
		
		} catch (IllegalArgumentException e) {
			TestLog.info("[RMDTestCaseClassificationMediaList][execute()]IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseClassificationMediaList][execute()]MetadataException " + e.getMessageId());
		}
		
		TestLog.info("[RMDTestCaseClassificationMediaList][execute()]Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[RMDTestCaseClassificationMediaList][unInit()]Inside unInit()");
		try {
			TestLog.info("[RMDTestCaseClassificationMediaList][unInit()] destroy metadataRequest");
			if (metadataRequest != null)
				metadataRequest.destroy();
			TestLog.info("[RMDTestCaseClassificationMediaList][unInit()] destroy metadataResponse");
			if (metadataResponseEvent != null)
				metadataResponseEvent.destroy();

			metadataManager = null;
			requestInfo = null;
			hashtable = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponseEvent = null;
			classification = null;
			System.gc();
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseClassificationMediaList][]MetadataException " + e.getMessageId());
		}
		
		TestLog.info("[RMDTestCaseClassificationMediaList][unInit()]Exit from unInit()");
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
									
									TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get Classification");
									classification = (Classification) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
									TestLog.info("Classification Media Details: ");
									if (classification != null) {
										
										if(classification.getClassificationKey() != null){
										
											setResult(PASS);
											printClassificationMedia(classification);
											
										}else {
											setResult(FAIL);
											
											break;
										}
										
										
									//	TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] BaseOffer Description : "+baseOffer.getDescription());
										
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
	
	public void printClassificationMedia(Classification c){
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] Inside printClassificationMedia()");
		
		MetadataList mediaList = null;
		Media media = null;
		
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] ClassificationMedia ShortName : "+c.getShortName());
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] ClassificationMedia ClassificationKey : "+c.getClassificationKey());
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] ClassificationMedia Name : "+c.getName());
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] ClassificationMedia ParentalRating : "+c.getParentalRating());
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] ClassificationMedia RecommendationAttributes : "+c.getRecommendationAttributes());
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] ClassificationMedia Type: "+c.getType());
		try {
			mediaList = c.getMediaList();
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] Exception : " +e.getMessage());
		}
		
		if (mediaList != null) {
			TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] MediaListSize: " + mediaList.size());
			if (mediaList.size() > 0) {
				for (int count = 0; count < mediaList.size(); count++) {
					TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] Media Item[" + count + "]--->");
					
					media = (Media)mediaList.get(count);
					
					if (media != null) {
						TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] MediaUri: " + media.getUri());
						TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] MediaType: " + media.getType());
					}
				}
			}
		}
		TestLog.info("[RMDTestCaseClassificationMediaList][printClassificationMedia()] Exit from printClassificationMedia()");
		
	}
}
