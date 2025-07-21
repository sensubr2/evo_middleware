package com.nds.droid.app.testcases.PIP;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public class PIP_055_StandbyAfterSwap  extends TestCase {
	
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
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	private boolean isInSTBNormalMode = false;
	private boolean isFirstTimePIPTuned = false;
	
	
	
	private int mainContextId = -1;
	private int pipContextId = -1;
	private int currentSTBMode = -2;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_055_StandbyAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_055_StandbyAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		systemManager = SystemManager.getInstance();
		
		try {
			TestLog.info("[PIP_055_StandbyAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
			TestLog.info("[PIP_055_StandbyAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_055_StandbyAfterSwap][init()] Wait for Tune in main");
			stall(20*1000);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_055_StandbyAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_055_StandbyAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_055_StandbyAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_055_StandbyAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_055_StandbyAfterSwap][execute()] Inside execute()");
		
		if(isInSTBNormalMode){
			
			try {
				TestLog.info("[PIP_055_StandbyAfterSwap][execute()] Tune in Main");
				streamManager.tune(mainServiceLocator,true);
				
				TestLog.info("[PIP_055_StandbyAfterSwap][execute()] Waiting for tune in Main");
				stall(PIPSuite.TUNE_STALL_TIME);
				
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_055_StandbyAfterSwap][execute()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("[PIP_055_StandbyAfterSwap][execute()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
			}
			
		} else {
			TestLog.debug("[PIP_055_StandbyAfterSwap][execute()] STB is not in normalmode");
		}

		TestLog.info("[PIP_055_StandbyAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] Inside unInit()");
		
		try {
			
			TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			if(isMainTuned){
				
				TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(pipPlayerContext != null){
				
				TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] Remove Listener from Player Context");
				pipPlayerContext.removeListener(listener);
				
				if(isPIPTuned){
					TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] Stop PIP Player Context");
					pipPlayerContext.stop();
				}
			}
			
		} catch (StreamException e) {
			TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] IllegalArgumetException : "+e.getMessage());
		}
		
		streamManager = null;
		systemManager = null;
		playerContextManager = null;
		playerContexts = null;
		mainPlayerContext = null;
		pipPlayerContext = null;
		listener = null;
		swapListener = null;
		
		TestLog.info("[PIP_055_StandbyAfterSwap][unInit()] Exit from unInit()");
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
						
						if(!isFirstTimePIPTuned){
							
							try {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get MainPlayerContext");
								mainPlayerContext = playerContextManager.getContext(mainContextId);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get PipPlayerContext");
								pipPlayerContext = playerContextManager.getContext(pipContextId);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Swap context");
								playerContextManager.swapContext(mainPlayerContext, pipPlayerContext, swapListener);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Wait for swap contexts");
								stall(PIPSuite.SWAP_STALL_TIME);
								
							} catch (PlayerContextException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()]PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
							} catch(IllegalArgumentException e){
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] IllegalArgumentException : "+e.getMessage());
							}
							
							isFirstTimePIPTuned = true;
							
						} else {
							setResult(PASS);
						}
						
							
						
					} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state stopped");
						isPIPTuned = false;
					}
					
				} else {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
					isPIPTuned = false;
					
					try {
						
						currentSTBMode = systemManager.getSTBOperatingMode();
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got current STB operation mode : "+currentSTBMode);
						
						if(currentSTBMode == SystemManager.OPERATING_MODE_STANDBY){
											
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Set STB operation mode to Normal");
							systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
							
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Wait stall for normal");
							stall(PIPSuite.STANDBY_STALL_TIME);
							
							isInSTBNormalMode = true;
						}
						
					} catch (InvalidParameterException e) {
						TestLog
								.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (PersistentStoreException e) {
						TestLog
							.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
					} 	
				}			
				break;
				
			default:
				break;
			} 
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
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get PlayerContexts. Size : "+playerContexts.length);
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Player Context Failed");
					}
				}
				
				//create PIP context
				for(int index = 0; index < playerContexts.length; index++){
					
					playerContext = playerContexts[index];
					
					if(playerContext.isPrimary()){
						
						
						try {
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Locator");
							locator = playerContext.getLocator();
							if(locator.getType() == 2){
								DVBEventLocator dvbEventLocator = (DVBEventLocator) locator;
								try {
									dvbServiceLocator = (DVBServiceLocator) dvbEventLocator.getServiceLocator();
								} catch (InvalidLocatorException e) {
									TestLog
										.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
								}
							}
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get Locator Type : "+dvbServiceLocator.getType());
							
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get PIP Locator Type : "+pipServiceLocator.getType());
							
						} catch (PlayerContextException e) {
							TestLog
									.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
						}
						
						if(dvbServiceLocator != null){
							try {
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Comparing locators");
								boolean success = dvbServiceLocator.compareLocator(pipServiceLocator);
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] After Comparing locators : "+success);
								if(success){
									isSwapped = true;
									
									TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] De Register StreamStateListener from SteramManager");
									streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
																		
									//break;
									
								} else {
									setResult(FAIL);
								}
							} catch (InvalidLocatorException e) {
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
							} catch (InvalidParameterException e) {
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
							}
							
						} else {
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Invalid locator : "+locator);
						}
						
					} else {
						
						pipPlayerContext = playerContext;
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Remove listener pipPlayerContext ");
						pipPlayerContext.removeListener(listener);
					}
										
				}
				
				if(isSwapped){
					
					try {
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Register StreamStateListener from SteramManager");
						streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
						
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Add listener pipPlayerContext ");
						pipPlayerContext.addListener(listener);
						
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stop stream");
						streamManager.getStream().stop();
						
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stall for stopping main stream");
						stall(PIPSuite.STOP_STALL_TIME);
						
					} catch (InvalidParameterException e) {
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
					}
					
					
				}
				
			} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
				setResult(FAIL);
			}
			
			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Exit from notifySwapStatus()");
		}
	}
	
	class StreamStateListenerImpl implements StreamStateListener{
		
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
									break;
								} else {
									mainContextId = playerContext.getContextID();
									TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Main ContextId : "+mainContextId);
								}
							}
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getService(PIPSuite.MAIN_CHANNEL).getServiceLocator();
							playerContext.select(pipServiceLocator);
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Wait for 2 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						} catch (PlayerContextException e) {
							if(e.getMessageId() == PlayerContextException.GET_FAILED){
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Get Player Context Failed");
							}
						}
						
					} else {
						try {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Tune to Locator in PIP Window");
							playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Waiting for tune in PIP");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						} catch (PlayerContextException e) {
							if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Select ServiceLocator Operation failed");
							}
						}
					}
					
				} else if(newState == StreamState.STREAM_STATE_STOPPED){
					
					TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Stream state stopped");
					isMainTuned = false;
					
					if(isPIPTuned && isSwapped){
						
						try {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Stop PIP Player Context");
							pipPlayerContext.stop();
							
							currentSTBMode = systemManager.getSTBOperatingMode();
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Got current STB operation mode : "+currentSTBMode);
							
							if(currentSTBMode == SystemManager.OPERATING_MODE_NORMAL){
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Set STB operation mode to Standby");
								systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Wait for standby");
								stall(PIPSuite.STANDBY_STALL_TIME);
								
							}
							
						} catch (PersistentStoreException e) {
							TestLog
									.info("[StreamStateListenerImpl][streamStateChanged()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
						} catch (InvalidParameterException e) {
							TestLog
							.info("[StreamStateListenerImpl][streamStateChanged()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
						} catch (PlayerContextException e) {
							TestLog
							.info("[StreamStateListenerImpl][streamStateChanged()] PersistentStoreException : "+e.getMessage());
						}	
						
						
						TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Stall for stopping pip stream");
						stall(PIPSuite.STOP_STALL_TIME);
					}
					
				}
				
			} else {
				TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
				isMainTuned = false;
			}
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Is Main Status : "+isMainTuned);
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Exit from streamStateChanged()");
		}
		
	}
	
}