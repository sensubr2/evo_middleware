package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.ContextSwapStatusListener;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;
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

public class PIP_041_RecordInPIPAfterSwap extends TestCase {
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	private PlayerContext pipPlayerContext = null;
	private PlayerContext mainPlayerContext = null;
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	SystemManager systemManager = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private ContextSwapStatusListenerImpl swapListener = new ContextSwapStatusListenerImpl();
	private StreamStateListenerImpl streamStateListener = new StreamStateListenerImpl();
	
	private RecordHelper recordHelper = null;
	private XTVEventLocator xtvEventLocator = null;
	private RecordXtvEventListenerImpl recordXtvEventListenerImpl = new RecordXtvEventListenerImpl();
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	private boolean isRecorded = false;
	
	private Service service = null;
	
	private Event event = null;
	
	private int mainContextId = -1;
	private int pipContextId = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		systemManager = SystemManager.getInstance();
		
		try {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			service = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			
			mainServiceLocator = service.getServiceLocator();
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] Wait for Tune in main");
			stall(20*1000);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_041_RecordInPIPAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_041_RecordInPIPAfterSwap][execute()] Inside execute()");
		TestLog.info("[PIP_041_RecordInPIPAfterSwap][execute()] Ending time for: "+EPGTime.getUTCCurrentTime());
		if(isSwapped){
			
			try {
				TestLog.info("[PIP_031_ChannelChangeinPIPAfterSwap][execute()] Register Listener with StreamStateListener");
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
								
				TestLog.info("[PIP_031_ChannelChangeinPIPAfterSwap][execute()] Request for System Status");
				systemManager.requestSystemStatus(SystemStatus.STREAM_STATE);
				
				
				TestLog.info("[PIP_031_ChannelChangeinPIPAfterSwap][execute()] Wait for Current status of main ");
				stall(10*1000);
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_031_ChannelChangeinPIPAfterSwap][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			}			
			
		} else {
			TestLog.debug("[PIP_041_RecordInPIPAfterSwap][execute()] Swapping failed");
		}

		TestLog.info("[PIP_041_RecordInPIPAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] Inside unInit()");
		
		try {
			
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			if(isMainTuned){
				
				TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] De Register RecordListener ");
			recordHelper.deRegisterRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
			
			if(recordHelper != null){
				
				if(isRecorded){
					
					TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] Cancel Recording XTVEvent");
					XTVManager.getInstance().cancelXTVEvent(xtvEventLocator,	CancelOption.USER_RECORD_SUSPEND);
					
					TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] Delet current Recorded event ");
					recordHelper.deleteRecord((XTVEvent) XTVManager.getInstance().getXTVEvent(xtvEventLocator));
					
				}
			}
			
			if(playerContextManager != null){
				
				TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] Remove Listener from Player Context");
				pipPlayerContext.removeListener(listener);
				
				if(isPIPTuned){
					TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] Stop PIP Player Context");
					pipPlayerContext.stop();
				}							
			}
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] InvalidLocatorException : "+e.getMessage());
		} catch (BookingException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e1) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] IllegalArgumetException : "+e.getMessage());
		}
		
		streamManager = null;
		systemManager = null;
		playerContextManager = null;
		playerContexts = null;
		mainPlayerContext = null;
		pipPlayerContext = null;
		listener = null;
		swapListener = null;
		
		TestLog.info("[PIP_041_RecordInPIPAfterSwap][unInit()] Exit from unInit()");
	}
	
	class StreamStateListenerImpl implements StreamStateListener {
		
		public void streamStateChanged(int streamType, int newState) {
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Inside streamStateChanged()");
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
			if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(newState == StreamState.STREAM_STATE_STARTED){
					
					isMainTuned = true;
					
					if(!isSwapped){

						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Get PlaterContext Manager");
						playerContextManager = PlayerContextManager.getInstance();
						
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Create playerContextManager");
						//create MainWindow Context
						try {
							playerContexts = playerContextManager.getContext();
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
							
							//create PIP context
							for(int index = 0; index < playerContexts.length; index++){
								
								playerContext = playerContexts[index];
								
								if(!playerContext.isPrimary()){
									TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Add Listener with PIP PlayerContext");
									playerContext.addListener(listener);
									pipContextId = playerContext.getContextID();
									TestLog.info("[StreamStateListenerImpl][streamStateChanged()] PIP ContextId : "+pipContextId);
									//break;
								} else {
									mainContextId = playerContext.getContextID();
									TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Main ContextId : "+mainContextId);
								}
							}
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getService(PIPSuite.PIP_CHANNEL).getServiceLocator();
							playerContext.select(pipServiceLocator);
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Wait for 2 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						} catch (PlayerContextException e) {
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
							
						}
						
					} else if (isSwapped){
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Success");
						
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Getting Event");
						event = PIPSuite.getEventfromService(service);
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Event name : "+event.getEventName());
						
						if(event != null){
							recordHelper = new RecordHelper();
							try {
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Registering Record Listeners ");
								recordHelper.registerRecordListener(recordXtvEventListenerImpl, recordXtvEventListenerImpl);
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Delete all recorded events");
								PIPSuite.deleteAllRecordedEvents();
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Starting Record");
								recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
								
								xtvEventLocator = recordHelper.currLoc;
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Waiting  for Record");
								stall(PIPSuite.RECORD_STALL_TIME);
								
							} catch (InvalidParameterException e) {
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] InvalidException : "+e.getMessage());
							} catch (BookingException e) {
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] BookingException : "+e.getMessageId()+" : "+e.getMessage());
							} catch (ConflictException e) {
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] ConflictException : "+e.getMessageId()+" : "+e.getMessage());
							}	
											
						}
						
						
					}
					
				} else if(newState == StreamState.STREAM_STATE_STOPPED){
					
					TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Stream state stopped");
					isMainTuned = false;
					
				}
				
			} else {
				TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
				isMainTuned = false;
			}
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Is Main Status : "+isMainTuned);
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Exit from streamStateChanged()");
		}
		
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
									
						if(!isSwapped){
						
							try {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get MainPlayerContext");
								mainPlayerContext = playerContextManager.getContext(mainContextId);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get PipPlayerContext");
								pipPlayerContext = playerContextManager.getContext(pipContextId);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Swap context");
								playerContextManager.swapContext(mainPlayerContext, pipPlayerContext, swapListener);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Remove listener");
								pipPlayerContext.removeListener(listener);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Wait for swap contexts");
								stall(PIPSuite.SWAP_STALL_TIME);
								
							} catch (PlayerContextException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()]PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
							} catch(IllegalArgumentException e){
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] IllegalArgumentException : "+e.getMessage());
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
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP Status : "+isPIPTuned);
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}

	class ContextSwapStatusListenerImpl implements ContextSwapStatusListener{
		
		public void notifySwapStatus(int swapStatus) {
			Locator locator = null;
			DVBServiceLocator dvbServiceLocator = null;
			
			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Inside notifySwapStatus()");

			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Swapping Status : "+swapStatus);

			if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
				
				try {
					
					playerContexts = playerContextManager.getContext();
					TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get PlayerContexts. Size : "+playerContexts.length);
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(playerContext.isPrimary()){
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Locator");
							locator = playerContext.getLocator();
							if(locator.getType() == 2){
								DVBEventLocator dvbEventLocator = (DVBEventLocator) locator;
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get DVB Service Locator");
								dvbServiceLocator = (DVBServiceLocator) dvbEventLocator.getServiceLocator();
								
							}
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Locator Type : "+dvbServiceLocator.getType());
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get PIP Locator Type : "+pipServiceLocator.getType());
														
							if(dvbServiceLocator != null){
								
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Comparing locators");
								boolean success = dvbServiceLocator.compareLocator(pipServiceLocator);
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] After Comparing locators : "+success);
								if(success){
									isSwapped = true;
									
									TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Register RB listener");
									streamManager.deRegisterListener(StreamRBListener.STREAM_STATE_LISTENER,streamStateListener);
									
									TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Before stall : "+EPGTime.getUTCCurrentTime());
									
									
									
								} else {
									TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Comparing locators failed. Success : "+success);
								}
								
							} else {
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Invalid locator : "+locator);
							}
							
						} else if(!playerContext.isPrimary()){
							pipPlayerContext = playerContext;
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Add listener ");
							pipPlayerContext.addListener(listener);
							
							/*TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Request for PIP System Status");
							pipPlayerContext.getCurrentStatus(PlayerContextEventType.EVENT_TYPE_STREAM_STATE);*/
							
						}
						
					}
					
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Player Context Failed");
					}
				} catch (InvalidParameterException e) {
					TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidParameterException : "+e.getMessageId() +" : "+e.getMessage());
				} catch (InvalidLocatorException e) {
					TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
				}	
				
				
			} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
				TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Swap contexts failed ");
				setResult(FAIL);
			}
			
			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Wait for RB start");
			stall(10*1000);
			
			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Exit from notifySwapStatus()");
		}
	}
	
	class RecordXtvEventListenerImpl implements RecordListener,XTVEventListener{

		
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
		
	}
	
}
