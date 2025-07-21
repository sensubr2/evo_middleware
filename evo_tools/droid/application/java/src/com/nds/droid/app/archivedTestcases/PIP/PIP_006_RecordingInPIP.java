package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

public class PIP_006_RecordingInPIP extends TestCase  implements StreamStateListener,PlayerContextStatusListener,RecordListener,XTVEventListener{
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private Service service = null;
	private Event event = null;
	private RecordHelper recordHelper = null;
	private XTVEventLocator xtvEventLocator  = null;
	
	private boolean isPIPTuned = false;
	private boolean isRecorded = false;
	private boolean isMainTuned = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_006_RecordingInPIP][init()] Inside init()");

		TestLog.info("[PIP_006_RecordingInPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
			
		try {
			TestLog.info("[PIP_006_RecordingInPIP][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_006_RecordingInPIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_006_RecordingInPIP][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_006_RecordingInPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_006_RecordingInPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_006_RecordingInPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_006_RecordingInPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		
		
		TestLog.info("[PIP_006_RecordingInPIP][execute()] Inside execute()");
		try {
			
			if(streamManager != null){
				TestLog.info("[PIP_006_RecordingInPIP][execute()] De Register Listener ");
				streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			}
			
			if(isMainTuned){
				TestLog.info("[PIP_006_RecordingInPIP][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog.info("[PIP_006_RecordingInPIP][execute()] De Register RecordListener ");
			recordHelper.deRegisterRecordListener(this, this);
			
			if(recordHelper != null){
				
				if(isRecorded){
					
					if(xtvEventLocator != null){
						
						TestLog.info("[PIP_006_RecordingInPIP][cancelCurrentRecordingEvents()] Cancel Recording XTVEvent");
						XTVManager.getInstance().cancelXTVEvent(xtvEventLocator,	CancelOption.USER_RECORD_SUSPEND);
						
						TestLog.info("[PIP_006_RecordingInPIP][execute()] Delet current Recorded event ");
						recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator));
						
					}			
					
				}
			}
				
			if(playerContextManager != null && playerContext != null){
				
				TestLog.info("[PIP_006_RecordingInPIP][execute()] Remove Listener from PlayerContext");
				playerContext.removeListener(this);
				
				TestLog.info("[PIP_006_RecordingInPIP][execute()] Stop PlayerContext");
				playerContext.stop();				
				
			}
			
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_006_RecordingInPIP][execute()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_006_RecordingInPIP][execute()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_006_RecordingInPIP][execute()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_006_RecordingInPIP][execute()] StreamException : "+e.getMessageId() +" : "+e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_006_RecordingInPIP][execute()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
		}
		
		stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
		
		TestLog.info("[PIP_006_RecordingInPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_006_RecordingInPIP][unInit()] Inside unInit()");
				
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		service = null;
		event = null;
		recordHelper = null;
		xtvEventLocator  = null;
		
		TestLog.info("[PIP_006_RecordingInPIP][unInit()] Exit from unInit()");
	}
	
	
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
					event = PIPSuite.getEventfromService(service);
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event name : "+event.getEventName());
					
					if(event != null){
						recordHelper = new RecordHelper();
						try {
							
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Registering Record Listeners ");
							recordHelper.registerRecordListener(this, this);
							
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Starting Record");
							recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
							
							xtvEventLocator = recordHelper.currLoc;
							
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


	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] RecordNotificationType : "+type);
		if (type == RecordNotificationType.RECORD_STARTED){
			
			isRecorded = true;
			
			TestLog.info("[RecordXtvEventListenerImpl][recordNotification()] TestCase is Passing");
			setResult(PASS);
			
	    } else {
			setResult(FAIL);
		}
	}

	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.info("[RecordXtvEventListenerImpl][xtvEventNotification()] xtvEventNotification Type : "+type);
		
	}
	
	
	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
				
				TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Create playerContextManager");
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Main ContextId : "+pipContextId);
						}
					}
					
					TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Tune to Locator in PIP Window");
					service = PIPSuite.getService(PIPSuite.PIP_CHANNEL);
					playerContext.select(service.getServiceLocator());
					
					TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Wait for 2 Secs");
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Get Player Context Failed");
					}
				}
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				
			}
			
		} else {
			TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_006_RecordingInPIP][streamStateChanged()] Exit from streamStateChanged()");
	}

}