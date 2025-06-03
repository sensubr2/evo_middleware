package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;

public class PIP_075_TuneBlockedSevirceInMainAfterStandby extends TestCase implements StreamStateListener, CAStatusListener, PlayerContextStatusListener, TimerListener  {

	private StreamManager streamManager = null;
	private SystemManager systemManager = SystemManager.getInstance();
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private VideoGuardManager videoGuardManager = null;
	private TimerManager timerManager = null;
	private DVBService service = null;
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isTunedBlockedService = false;
	private boolean isStreamStopped = false;
	
	private int pipContextId = -1;
	private int currentSTBMode = -2;
	private int waitInMiliSeconds = 4500;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Inside init()");
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Remove Blocked Services");
		PIPSuite.removeBlockedServices();
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Tune in Main");
			service = (DVBService) PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(service.getServiceLocator());
						
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] Inside execute()");
		
		try {
			
			if(isMainTuned){
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] Remove all Blocked Services");
			PIPSuite.removeBlockedServices();
			
			if(playerContext != null){
				
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] Stop PIP Player Context");
				playerContext.stop();
										
			}
			
			if(currentSTBMode == SystemManager.OPERATING_MODE_STANDBY){
				
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] Set STB operation mode to Normal");
				systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
				
			}
			
			
			stall(PIPSuite.STOP_STALL_TIME);
				
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog
				.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (PersistentStoreException e) {
			TestLog
				.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
		}	
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] Inside unInit()");
		try {
			
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] De Register CAStatusListener");
			videoGuardManager.deRegisterCAStatusListener(this);
			
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] De Register TimerListener");
			timerManager.deRegisterTimerListener(this);
			
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] Remove all Blocked Services");
			PIPSuite.removeBlockedServices();
			
			if(playerContext != null){
				
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] Remove Listener from Player Context");
				playerContext.removeListener(this);
													
			}
				
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] InvalidParameterException : " + e.getMessage());
		}
		
		  
		streamManager = null;
		systemManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		videoGuardManager = null;
		timerManager = null;
		service = null;
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][unInit()] Exit from unInit()");
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
					isPIPTuned = true;
					
					try {
						TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Register CAStatus Listener");
						videoGuardManager.registerCAStatusListener(this);
						
						service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
						
						if(PIPSuite.blockService(service)){
							TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Tune to blocked service");
							streamManager.tune(service.getServiceLocator(),true);
							
						}				
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (InvalidLocatorException e) {
						TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
					}
					 
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
					
					if(isTunedBlockedService && !isMainTuned){
						
						try {
							
							currentSTBMode = systemManager.getSTBOperatingMode();
							TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Got current STB operation mode : "+currentSTBMode);
							
							if(currentSTBMode == SystemManager.OPERATING_MODE_STANDBY){
								
								timerManager = new TimerManager();
								timerManager.registerTimerListener(this);
								
								TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Set STB operation mode to Normal");
								systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
								
								TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Wait stall for normal");
								stall(PIPSuite.STANDBY_STALL_TIME);
								
								timerManager.setWaitTime(waitInMiliSeconds);
								
								
							}
							
							
						} catch (InvalidParameterException e) {
							TestLog
									.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (PersistentStoreException e) {
							TestLog
								.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
						}
						
					}
				}
				
			} else {
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}
			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Is PIP Tuned status : "+isPIPTuned);
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	
	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			EventLocator eventLocator, int notificationType) {
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] Inside caStatusChange()");
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] Got caStatusChange Callback" + notificationType);

		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] Current Channel Number : "+ service.getServiceChannelNumber());

		CAMessage caMsg = caStatus.getCAMessage();

		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] CA Message Number : " + caMsg.getNumber());

		if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] Got CA Status as Channel Blocked");
			isMainTuned = true;
			
			if(!isTunedBlockedService){
				isTunedBlockedService = true;
				
				try {
					TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] Stop stream");
					streamManager.getStream().stop();
					
					TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] Wait for Stop stream");
					stall(PIPSuite.STOP_STALL_TIME);
				} catch (StreamException e) {
					TestLog
							.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] StreamException : "+e.getMessageId());
				}
				
				
			} else {
				setResult(PASS);
			}
			
			//setResult(PASS);
			//stall(0);
			
			
			
		} else {
			setResult(FAIL);
		}
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][caStatusChange()] Exit from caStatusChange()");
		
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Inside streamStateChanged()");
	    
		 TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		    
		 if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
				
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
					
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Create playerContextManager");
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
							
					playerContext = playerContexts[index];
							
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
								//mainContextId = playerContext.getContextID();
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Main ContextId : "+pipContextId);
						}
					}
						
					TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
						
					TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Wait for 2 Secs");
					stall(PIPSuite.TUNE_STALL_TIME);
						
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
					TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Get Player Context Failed");
					}
				}
										
					
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				if(isTunedBlockedService){
					
					if(playerContext != null){
						
						
						try {
							TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Stop PIP Player Context");
							playerContext.stop();
														
							currentSTBMode = systemManager.getSTBOperatingMode();
							TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Got current STB operation mode : "+currentSTBMode);
							
							if(currentSTBMode == SystemManager.OPERATING_MODE_NORMAL){
								
								TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Set STB operation mode to Standby");
								systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
								
								TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Wait stall for standby");
								stall(PIPSuite.STANDBY_STALL_TIME);
								
							}
							
						} catch (PlayerContextException e) {
							TestLog
									.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] PlayerContextException : "+e.getMessageId());
						} catch (InvalidParameterException e) {
							TestLog
								.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (PersistentStoreException e) {
							TestLog
								.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
						}
												
					}
					
					
				}
			}
				
		} else {
			TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
			
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Is Main Status : "+isMainTuned);
			
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][streamStateChanged()] Exit from streamStateChanged()");
		
	}

	public void waitTimeComplete() {
		
		TestLog.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][waitTimeComplete()] Tune to blocked service");
		try {
			streamManager.tune(service.getServiceLocator(),true);
		} catch (InvalidLocatorException e) {
			TestLog
					.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][waitTimeComplete()] InvalidLocatorException : "+e.getMessageId());
		} catch (StreamException e) {
			TestLog
					.info("[PIP_075_TuneBlockedSevirceInMainAfterStandby][waitTimeComplete()] StreamException : "+e.getMessageId());
		}
		
	}

}
