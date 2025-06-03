package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService extends TestCase implements StreamStateListener,ConflictListener{

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	
	private RecordHelper recordHelper = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	
	private Service service = null;
	private Service pipService = null;
	private Service otherService = null;
	
	private Event event = null;
	private Event pipEvent = null;
	private Event otherEvent = null;
	
	private XTVEventLocator xtvEventLocator1 = null;
	private XTVEventLocator xtvEventLocator2 = null;
	private XTVEventLocator xtvEventLocator3 = null;
	
	private XTVEventFilter xtvEventFilter = null;
	private XTVEventList xtvEventList = null;
	private XTVEvent xtvEvent = null;
	
	private boolean isPIPTuned = false;
	private boolean isPlayBackStarted = false;
	private boolean isRecordStarted = false;
	private boolean isPipRecordStarted = false;
	
	private int pipContextId = -1;
	private int liveTuners  = 0;
	private int recordingTuners = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Inside init()");
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Get RecordHelper");
		recordHelper = new RecordHelper();

		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Delete all recorded events");
		PIPSuite.deleteAllRecordedEvents();
		
		try {
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Register recordXtvEventListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Register recordXtvEventListener");
			recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Creating XtvEventFilter");
			xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Set filter with record type");
			xtvEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Get xtvEventList");
			xtvEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xtvEventFilter,XTVSortType.EVENT_START_TIME);
		
			
			TestLog.debug("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] xtvEventList size : " + xtvEventList.size());
			
			if (xtvEventList.size() > 0) {
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Get xtvEvent");
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				
				// playback started
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Start playback");
				streamManager.playback((XTVEventLocator) xtvEvent.getEventLocator(), 0);
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Wait for playback");
				stall(PIPSuite.PLAYBACK_STALL_TIME);	
				
			}
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] BookingException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
		} catch (Exception e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Exception:  "+e.getMessage());
		}
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][init()] Exit from init()");
		return true;
	}
	
	
	public void execute() {
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Inside execute()");
		if(isPipRecordStarted){
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Getting Service");
			otherService = PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Getting Event");
			otherEvent = PIPSuite.getEventfromService(otherService);
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Event name : "+otherEvent.getEventName());
			
			if(otherEvent != null){
				
				try {
					
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Registering ResourceConflictManagement Listener ");
					recordHelper.registerRCMListener(this);
					
					
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Starting Record");
					xtvEventLocator3 = PIPSuite.addXTVBooking(otherEvent, BookingType.SCHEDULER_RECORD,true);
					
					
				} catch (InvalidParameterException e) {
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] InvalidException : "+e.getMessage());
				} catch (BookingException e) {
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
				} catch (ConflictException e) {
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
				}	
								
			}
			
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Waiting Record");
			stall(PIPSuite.RECORD_STALL_TIME);
			
		}
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][execute()] Exit from execute()");

	}

	public void unInit() {
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] Inside unInit()");
		
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isPlayBackStarted){
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(recordHelper != null){
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] De Register RecordListener ");
				recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] De Register RCMListener ");
				recordHelper.deRegisterRCMListener(this);
				
				if(isRecordStarted){
					
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator1,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator1));
					
				}
				
				if(isPipRecordStarted){
					
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator2,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator2));
										
				}
			}
			
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] Remove Listener from PlayerContext");
				playerContext.removeListener(listener);
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] Stop PlayerContext");
				playerContext.stop();				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;
		recordHelper = null;
		recordXtvEventListenerImpl = null;
		service = null;
		pipService = null;
		otherService = null;
		event = null;
		pipEvent = null;
		otherEvent = null;
		xtvEventLocator1 = null;
		xtvEventLocator2 = null;
		xtvEventLocator3 = null;
		xtvEventFilter = null;
		xtvEventList = null;
		xtvEvent = null;
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][unInit()] Exit from unInit()");

	}
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			
			StreamStateEvent streamStateEvent = null;
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()){
			
			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				
				TestLog
					.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
				
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
						isPIPTuned = true;
						
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Getting Event");
						
						pipEvent = PIPSuite.getEventfromService(pipService);
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event name : "+pipEvent.getEventName());
						
						if(pipEvent != null){
							
							try {
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Starting Record");
								recordHelper.addXTVBooking(pipEvent, BookingType.SCHEDULER_RECORD);
								xtvEventLocator2 = recordHelper.currLoc;
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Waiting Record");
								stall(PIPSuite.RECORD_STALL_TIME);
								
							} catch (InvalidParameterException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidException : "+e.getMessage());
							} catch (BookingException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
							} catch (ConflictException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
							}	
								
						}
						
					} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state stopped");
						isPIPTuned = false;
					}
					
				} else {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
					isPIPTuned = false;
				}			
				break;
				
			default:
				break;
			} 
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP status : "+isPIPTuned);
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}


	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
		public void recordNotification(EventLocator eventLocator, int type,
				int reason) {
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
			if (type == RecordNotificationType.RECORD_STARTED){
				
				if(isPlayBackStarted && !isRecordStarted){
					isRecordStarted = true;
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Add Listener with PIP PlayerContext");
								playerContext.addListener(listener);
								pipContextId = playerContext.getContextID();
								TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] PIP ContextId : "+pipContextId);
								break;
							} else {
								//mainContextId = playerContext.getContextID();
								pipContextId = playerContext.getContextID();
								TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Main ContextId : "+pipContextId);
							}
						}
						
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Tune to Locator in PIP Window");
						pipService = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
						playerContext.select(pipService.getServiceLocator());
						
						TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Wait for tune in pip");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] Get Player Context Failed");
						}
					}
					
				} else if(isRecordStarted){
					
					isPipRecordStarted = true;
					
				}
				
				//setResult(PASS);
				
		    } else {
				//setResult(FAIL);
			}
		}

		
		public void xtvEventNotification(EventLocator eventLocator, int type,
				int eventPropertyType) {
			TestLog.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "+type);
			
		}
		
	}
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			isPlayBackStarted = false;
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Stream state is Live");
			
		} else if(streamType == StreamType.PLAYBACK){
			if(newState == StreamStateListener.STREAM_STARTED){
				isPlayBackStarted = true;
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Getting Service");
				service = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Getting Event");
				event = PIPSuite.getEventfromService(service);
				
				TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Event name : "+event.getEventName());
				
				if(event != null){
					
					try {
						
						TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Registering Record Listeners ");
						recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
						
						TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Starting Record");
						recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
						xtvEventLocator1 = recordHelper.currLoc;
						
						TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Waiting Record");
						stall(PIPSuite.RECORD_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] InvalidException : "+e.getMessage());
					} catch (BookingException e) {
						TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (ConflictException e) {
						TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
					}	
						
				}
				
				
			} else {
				setResult(FAIL);
			}
		} else {
			TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isPlayBackStarted = false;
		}
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Is PlayBack Started Status : "+isPlayBackStarted);
		
		TestLog.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][streamStateChanged()] Exit from streamStateChanged()");
	}
	
	public boolean conflictNotification(int xtvConflictType,int conflictIdentifier, int conflictReason) {
		TestLog
				.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Inside conflictNotification()");
		Locator[] locators = null;
		DVBServiceLocator locator = null;
		EventList eventList = null;
		XTVEventLocator xtvLocator = null;

		TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Xtv Conflict Type : " + xtvConflictType);
		TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Conflict Identifier : " + conflictIdentifier);
		TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Conflict Reason : " + conflictReason);

		try {
			TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Opening session");
			int sessionHandle = ResourceConflictManager.getInstance().openConflictSession(conflictIdentifier);

			TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Getting conflict Event List");
			eventList = ResourceConflictManager.getInstance().getConflictEventList(conflictIdentifier, sessionHandle,QueryType.MONITORING_AFFECTING_SET);
			
			TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Event List Size is : "+eventList.size());
			for(int index = 0; index < eventList.size(); index++){
				
				TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Get XTVLocator ");
				xtvLocator = (XTVEventLocator) eventList.getEventLocatorAt(index);
				
				TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] XTVLocator id  : "+xtvLocator.getXTVEventId());
				
				if(xtvLocator.getXTVEventId() == 10000000){
					
					liveTuners++;
					
				} else {
					TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator1));
					TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator2));
					TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Comparing Locators  : "+xtvLocator.compareLocator(xtvEventLocator3));
				}
				
				
			}
			
			if(liveTuners > 0){
				TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Get Locators ");
				locators = ResourceConflictManager.getInstance().getConflictLiveLocators();

				for (int i = 0; i < locators.length; i++) {
					TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Get Locator ");
					locator = (DVBServiceLocator) locators[i];
					TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Locator  : "+ i + " : " + locator.getType());
					TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Locator  : "+ i + " : " +locator.getServiceId());
				}
			}
			
			if(recordingTuners > 0){
				
			}
			
			switch (xtvConflictType) {
			case ConflictType.TUNER_IMMEDIATE:

				if (conflictReason == ConflictReason.RECORD_STARTING) {
					TestLog
							.info("[PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService] [conflictNotification()]"
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					setResult(PASS);
				} else {

					TestLog
							.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
					setResult(FAIL);
				}

				break;

			default:
				break;
			}

			/* Release ConflictIdentifier */
			// ResourceConflictManager.getInstance().releaseConflictIdentifier(conflictIdentifier);
			
			TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Closing session");
			 ResourceConflictManager.getInstance().closeConflictSession(conflictIdentifier, sessionHandle);
			
		} catch (ConflictException e) {
			TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] ConflictException : "+ e.getMessageId() + " : " + e.getMessage());
			// setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] InvalidLocatorException : "+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info(" [PIP_067_PlayBackRecordinginMainTuneRecordinginPIPRecordingOtherService][conflictNotification()] Exit from conflictNotification()");
		return false;
	}

}