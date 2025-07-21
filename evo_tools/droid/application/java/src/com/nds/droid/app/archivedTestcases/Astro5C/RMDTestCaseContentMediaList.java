package com.nds.droid.app.testcases.Astro5C;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.GroupInfo;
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

public class RMDTestCaseContentMediaList extends TestCase {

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
	TestCaseParam tcp;
	BaseContent baseContent = null;
	MetadataResponseEvent metadataResponseEvent;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		
		System.out.println("[RMDTestCaseContentMediaList][init()]Inside Init()");
		try {
			tcp = param;
	
			TestLog.info("[RMDTestCaseContentMediaList][init()] Get inputs");
			contentid = ParameterExtractor.getStringParamValue(tcp, "ContentId");
			contentInstanceid = ParameterExtractor.getStringParamValue(tcp, "ContentInstanceId");
			
			TestLog.info("[RMDTestCaseContentMediaList][init()] Get metadataManager");
			metadataManager = MetadataManager.getInstance();
			
			TestLog.info("[RMDTestCaseContentMediaList][init()]Create requestInfo");
			requestInfo = metadataManager.createRequestInfo();

			TestLog.info("[RMDTestCaseContentMediaList][init()]Create hashtable");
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

			TestLog.info("[RMDTestCaseContentMediaList][init()]Create parambag");
			
		
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramBag = metadataManager.createParamBag(paramArr);

			TestLog.info("[RMDTestCaseContentMediaList][init()]set requestInfo");
			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
						
			TestLog.info("[RMDTestCaseContentMediaList][init()] create metadataRequest");
			metadataRequest = metadataManager.createMetadataRequest(requestInfo,paramBag);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.info("[RMDTestCaseContentMediaList][init()]IllegalArgumentException " + e.getMessage());
			status = false;
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseContentMediaList][init()]MetadataException " + e.getMessage());
			status = false;
		}
		
		TestLog.info("[RMDTestCaseContentMediaList][init()]Exit from Init()");
		
		return status;
	}

	public void execute() {

		TestLog.info("[RMDTestCaseContentMediaList][execute()]Inside execute()");
		try {
			TestLog.info("[RMDTestCaseContentMediaList][execute()] RegisterMetadataRequestListener");
			metadataRequest.registerMetadataRequestListener(listener);
			
			TestLog.info("[RMDTestCaseContentMediaList][execute()] Send metadataRequest");
			metadataRequest.send();
			
			TestLog.info("[RMDTestCaseContentMediaList][execute()] Wait for response");
			stall(Astro5CSuite.RMD_REQUEST_STALL_TIME);
		
		} catch (IllegalArgumentException e) {
			TestLog.info("[RMDTestCaseContentMediaList][execute()]IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseContentMediaList][execute()]MetadataException " + e.getMessageId());
		}
		
		TestLog.info("[RMDTestCaseContentMediaList][execute()]Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[RMDTestCaseContentMediaList][unInit()]Inside unInit()");
		try {
			TestLog.info("[RMDTestCaseContentMediaList][unInit()] destroy metadataRequest");
			if (metadataRequest != null)
				metadataRequest.destroy();
			TestLog.info("[RMDTestCaseContentMediaList][unInit()] destroy metadataResponse");
			if (metadataResponseEvent != null)
				metadataResponseEvent.destroy();

			metadataManager = null;
			requestInfo = null;
			hashtable = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponseEvent = null;
			baseContent = null;
			System.gc();
		} catch (MetadataException e) {
			TestLog.info("[RMDTestCaseContentMediaList][]MetadataException " + e.getMessageId());
		}
		
		TestLog.info("[RMDTestCaseContentMediaList][unInit()]Exit from unInit()");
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
									
									TestLog.info("[MetadataRequestListenerImpl][notifyMetadataResponse()]Get baseContent");
									baseContent = (BaseContent) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
									TestLog.info("baseContentList Media Details: ");
									if (baseContent != null) {
																		
											setResult(PASS);
											printBaseContentMedia(baseContent);
									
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
	
	public void printBaseContentMedia(BaseContent bc){
		
		TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] Inside printBaseContentMedia()");
		
		GroupInfo groupInfo = null;
		
		if(bc != null){
			
			//TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ContentId: " + bc.getContentId());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia Content type: " + bc.getType());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia isAdult: " + bc.isAdult());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ContentSource: " + bc.getSource());
			//TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ContentInstanceId: "+ bc.getInstanceId());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia EventId: " + bc.getEventId());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ParentalRating: "+ bc.getParentalRating());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ContentTitle: " + bc.getTitle());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia GroupInfo: " + bc.getGroupInfo());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia Service: " + bc.getService());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ContentDuration: " + bc.getDuration());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ContentStartTime: " + bc.getStartTime());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia StarRating: " + bc.getStarRating());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia AudioType: " + bc.getAudioType());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia AspectRatio: " + bc.getAspectRatio());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia VideoFormat: " + bc.getVideoFormat());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia EndAvailibility: "+ bc.getEndAvailibility());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ProductionYear: "+ bc.getProductionYear());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ProductionLocation: "+ bc.getProductionLocation());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia isCatchup: " + bc.isCatchup());
			TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia GroupInfo ");
			
			groupInfo = bc.getGroupInfo();
			
			if(groupInfo != null){
				
				TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia SeriesId: " + groupInfo.getId());
				TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia ParentLocator: " + groupInfo.getParentLocator());
				TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia GroupType: " + groupInfo.getType());
				TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia EpisodeTitle: " + groupInfo.getEpisodeTitle());
				TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia SeasonNumber: " + groupInfo.getSeasonNumber());
				TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia EpisodeNumber: " + groupInfo.getEpisodeNumber());
				TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] BaseContentMedia MemberCount: " + groupInfo.getMemberCount());
				
			}
		}
		
		TestLog.info("[RMDTestCaseContentMediaList][printBaseContentMedia()] Exit from printBaseContentMedia()");
		
	}
}
