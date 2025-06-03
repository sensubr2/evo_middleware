package com.nds.droid.app.testcases.PIP;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.BlockedChannelStatusEvent;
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

public class PIP_076_TuneBlockedSevirceInPIPAfterStandby  extends TestCase implements StreamStateListener, CAStatusListener, PlayerContextStatusListener, TimerListener  {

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
	private boolean isPIPFirstTimeTuned = false;
	
	private int pipContextId = -1;
	private int currentSTBMode = -2;
	private int waitInMiliSeconds = 4500;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Inside init()");
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Remove Blocked Services");
		PIPSuite.removeBlockedServices();
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Tune in Main");
			service = (DVBService) PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			streamManager.tune(service.getServiceLocator());
						
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] Inside execute()");
		
		try {
			
			if(isMainTuned){
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] Remove all Blocked Services");
			PIPSuite.removeBlockedServices();
			
			if(playerContext != null){
				
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] Stop PIP Player Context");
				playerContext.stop();
										
			}
			
			if(currentSTBMode == SystemManager.OPERATING_MODE_STANDBY){
				
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] Set STB operation mode to Normal");
				systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
				
			}
			
			
			stall(PIPSuite.STOP_STALL_TIME);
				
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog
				.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (PersistentStoreException e) {
			TestLog
				.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
		}	
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] Inside unInit()");
		try {
			
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] De Register CAStatusListener");
			videoGuardManager.deRegisterCAStatusListener(this);
			
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] De Register TimerListener");
			timerManager.deRegisterTimerListener(this);
			
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] Remove all Blocked Services");
			PIPSuite.removeBlockedServices();
			
			if(playerContext != null){
				
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] Remove Listener from Player Context");
				playerContext.removeListener(this);
													
			}
				
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] InvalidParameterException : " + e.getMessage());
		}
		
		  
		streamManager = null;
		systemManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		videoGuardManager = null;
		timerManager = null;
		service = null;
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][unInit()] Exit from unInit()");
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		
		
		StreamStateEvent streamStateEvent = null;
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		
		switch (playerContextEvent.getType()){
		
		case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
			
			TestLog
				.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Got StreamStaeEvent");
			streamStateEvent = (StreamStateEvent) playerContextEvent;
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
			
			if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
				
				if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
					
					isPIPTuned = true;
					
					if(!isPIPFirstTimeTuned){
						isPIPTuned = true;
						try {
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Stop PIP Player Context");
							playerContext.stop();
							stall(PIPSuite.STOP_STALL_TIME);
						} catch (PlayerContextException e) {
							TestLog
									.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] PlayerContextException : "+e.getMessageId());
						}
						
						isPIPFirstTimeTuned = true;
					} else {
						isPIPTuned = true;
					}
					
				} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
					TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Stream state stopped");
					isPIPTuned = false;
					
					
					if(!isTunedBlockedService && isMainTuned){
						
						try {
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Register CAStatus Listener");
							videoGuardManager.registerCAStatusListener(this);
							
							service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
							
							if(PIPSuite.blockService(service)){
								TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Tune to blocked service");
								playerContext.select(service.getServiceLocator());
								
								stall(PIPSuite.TUNE_STALL_TIME);
							}				
							
						} catch (InvalidParameterException e) {
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (PlayerContextException e) {
							TestLog
									.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] PlayerContextException : "+e.getMessageId());
						}
						
					} else if(isTunedBlockedService && !isMainTuned){
						
						try {
							
							currentSTBMode = systemManager.getSTBOperatingMode();
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Got current STB operation mode : "+currentSTBMode);
							
							if(currentSTBMode == SystemManager.OPERATING_MODE_STANDBY){
								
								timerManager = new TimerManager();
								timerManager.registerTimerListener(this);
								
								TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Set STB operation mode to Normal");
								systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
								
								TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Wait stall for normal");
								stall(PIPSuite.STANDBY_STALL_TIME);
								
								timerManager.setWaitTime(waitInMiliSeconds);
								
								
							}
							
							
						} catch (InvalidParameterException e) {
							TestLog
									.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (PersistentStoreException e) {
							TestLog
								.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
						}
						
					}
				}
				
			} else {
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
				isPIPTuned = false;
			}
			
			break;
		
			case PlayerContextEventType.EVENT_TYPE_BLOCKED_CHANNEL_STATUS:
			
				BlockedChannelStatusEvent blockedChannelStatusEvent = (BlockedChannelStatusEvent) playerContextEvent;
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] BlockedChannelStatusEvent Type : "+blockedChannelStatusEvent.getType());

				CAMessage caMsg = blockedChannelStatusEvent.getCAMessage();

				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] CA Message Number : " + caMsg.getNumber());

				if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got CA Status as Channel Blocked");
					
					isPIPTuned = true;
					
					if(!isTunedBlockedService){
						isTunedBlockedService = true;
						
						try {
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][CAStatusChange()] Stop stream");
							streamManager.getStream().stop();
							
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][CAStatusChange()] Wait for Stop stream");
							stall(PIPSuite.STOP_STALL_TIME);
						} catch (StreamException e) {
							TestLog
									.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][CAStatusChange()] StreamException : "+e.getMessageId());
						}
						
						
					} else {
						setResult(PASS);
                        TestLog.info("PIP_076_TuneBlockedSevirceInPIPAfterStandby : Testcase passed");
					}
					
				} else {
					setResult(FAIL);
				}
			
			break;
			
		default:
			break;
		} 
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Is PIP Tuned status : "+isPIPTuned);
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}

	
	public void caStatusChange(CAStatus caStatus, int purchaseStatus,
			EventLocator eventLocator, int notificationType) {
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] Inside caStatusChange()");
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] Got caStatusChange Callback" + notificationType);

		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] Current Channel Number : "+ service.getServiceChannelNumber());

		CAMessage caMsg = caStatus.getCAMessage();

		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] CA Message Number : " + caMsg.getNumber());

		if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] Got CA Status as Channel Blocked");
			isMainTuned = true;
			
			if(!isTunedBlockedService){
				isTunedBlockedService = true;
				
				try {
					TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] Stop stream");
					streamManager.getStream().stop();
					
					TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] Wait for Stop stream");
					stall(PIPSuite.STOP_STALL_TIME);
				} catch (StreamException e) {
					TestLog
							.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] StreamException : "+e.getMessageId());
				}
				
				
			} else {
				setResult(PASS);
			}
			
			
			
		} else {
			setResult(FAIL);
		}
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][caStatusChange()] Exit from caStatusChange()");
		
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Inside streamStateChanged()");
	    
		 TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		    
		 if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
				
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
					
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Create playerContextManager");
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
							
					playerContext = playerContexts[index];
							
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
								//mainContextId = playerContext.getContextID();
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Main ContextId : "+pipContextId);
						}
					}
						
					TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
						
					TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Wait for 2 Secs");
					stall(PIPSuite.TUNE_STALL_TIME);
						
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
					TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Get Player Context Failed");
					}
				}
										
					
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
				if(isTunedBlockedService){
					
					if(playerContext != null){
						
						
						try {
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Stop PIP Player Context");
							playerContext.stop();
														
							currentSTBMode = systemManager.getSTBOperatingMode();
							TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Got current STB operation mode : "+currentSTBMode);
							
							if(currentSTBMode == SystemManager.OPERATING_MODE_NORMAL){
								
								TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Set STB operation mode to Standby");
								systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
								
								TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Wait stall for standby");
								stall(PIPSuite.STANDBY_STALL_TIME);
								
							}
							
						} catch (PlayerContextException e) {
							TestLog
									.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] PlayerContextException : "+e.getMessageId());
						} catch (InvalidParameterException e) {
							TestLog
								.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (PersistentStoreException e) {
							TestLog
								.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
						}
												
					}
					
					
				}
			}
				
		} else {
			TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
			
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Is Main Status : "+isMainTuned);
			
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][streamStateChanged()] Exit from streamStateChanged()");
		
	}

	public void waitTimeComplete() {
		
		TestLog.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][waitTimeComplete()] Tune to blocked service");
		try {
			playerContext.select(service.getServiceLocator());
			
			stall(PIPSuite.TUNE_STALL_TIME);
		} catch (PlayerContextException e) {
			TestLog
					.info("[PIP_076_TuneBlockedSevirceInPIPAfterStandby][waitTimeComplete()] PlayerContextException : "+e.getMessageId());
		}
		
	}

}
