package com.nds.droid.app.testcases.PIP;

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
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

public class PIP_050_LivePausePlayFastFarwordinMainAfterSwap  extends TestCase {
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	private PlayerContext pipPlayerContext = null;
	private PlayerContext mainPlayerContext = null;
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	
	private PlayerContext playerContextbeforeRBPause = null;
	private PlayerContext playerContextafterRBPause = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private ContextSwapStatusListenerImpl swapListener = new ContextSwapStatusListenerImpl();
	private StreamRBListenerImpl rbListener = new StreamRBListenerImpl();
	private StreamStateListenerImpl streamStateListener = new StreamStateListenerImpl();
	private StreamSpeedListenerImpl streamSpeedListener = new StreamSpeedListenerImpl();
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	private boolean isRBStarted = false;
	private boolean isLivePaused = false;
	private boolean isRBPlayBackStarted = false;
	private boolean isRBFastForwardStarted = false;
	
	private int mainContextId = -1;
	private int pipContextId = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		
		try {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL);
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] Wait for Tune in main");
			stall(20*1000);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] Inside execute()");
		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] Ending time for RB : "+EPGTime.getUTCCurrentTime());
		if(isSwapped && isRBStarted){
			
			try {
				
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] Register Listener with StreamSpeedListener");
				streamManager.registerListener(StreamSpeedListener.STREAM_SPEED_LISTENER, streamSpeedListener);
				
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] Setting speed to ZERO");
				streamManager.getStream().setSpeed(0);
				
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] Wait for live pause");
				stall(PIPSuite.LIVE_PAUSE_STALL_TIME);
				
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] Get PIP PlayerContext");
				playerContextbeforeRBPause = playerContextManager.getContext(pipContextId);
				
				isLivePaused = true;
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (PlayerContextException e) {
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
			}
			
			
		} else {
			TestLog.debug("Swap contexts failed");
		}

		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] Inside unInit()");
		
		try {
			
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			streamManager.deRegisterListener(StreamListener.STREAM_SPEED_LISTENER, streamSpeedListener);	
			
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] De Register RB Listener from SteramManager");
			streamManager.deRegisterListener(StreamListener.RB_LISTENER, rbListener);
			
			if(isMainTuned){
				
				TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(playerContextManager != null){
								
				if(pipPlayerContext != null){
					
					TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] Remove Listener from Player Context");
					pipPlayerContext.removeListener(listener);
					
					if(isPIPTuned){
						TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] Stop PIP Player Context");
						pipPlayerContext.stop();
					}
				}
							
			}
			
		} catch (StreamException e1) {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] IllegalArgumetException : "+e.getMessage());
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		mainPlayerContext = null;
		pipPlayerContext = null;
		listener = null;
		swapListener = null;
		
		TestLog.info("[PIP_050_LivePausePlayFastFarwordinMainAfterSwap][unInit()] Exit from unInit()");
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
							if(e.getMessageId() == PlayerContextException.GET_FAILED){
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Get Player Context Failed");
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
				//setResult(PASS);
				//create MainWindow Context
				try {
					
					TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Register RB listener");
					streamManager.registerListener(StreamRBListener.RB_LISTENER,rbListener);
					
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
									
									TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Wait for RB start");
									stall(20*1000);
									
								} else {
									TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Comparing locators failed. Success : "+success);
								}
								
							} else {
								TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Invalid locator : "+locator);
							}
							
						} else{
							TestLog
								.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get pipContextId : "+playerContext.getContextID());
							pipContextId = playerContext.getContextID();
							pipPlayerContext = playerContext;
							//TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Remove PIP PlayerContext Listener");
							//pipPlayerContext.removeListener(listener);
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
			
			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Exit from notifySwapStatus()");
		}
	}
	
		
	class StreamRBListenerImpl implements StreamRBListener {
		
		public void rbStateChanged(int newState) {
			TestLog.info("[StreamRBListenerImpl][rbStateChanged()] Inside rbStateChanged()");
			
			TestLog.info("[StreamRBListenerImpl][rbStateChanged()] NewState : "+ newState + " Swapped Status : "+isSwapped);
			if(newState == StreamRBListener.RB_STARTED){
				if(isSwapped){
					//setResult(PASS);
					
					isRBStarted = true;
					
					
				} else {
					TestLog.info("[StreamRBListenerImpl][rbStateChanged()] Checking condition NewState is : "+newState);
					//setResult(FAIL);
				}
			} else {
				TestLog.info("[StreamRBListenerImpl][rbStateChanged()] NewState is : "+newState);
				//setResult(FAIL);
			}
					
			TestLog.info("[StreamRBListenerImpl][rbStateChanged()] Exit from rbStateChanged()");
		}
		
	}
	
	class StreamSpeedListenerImpl implements StreamSpeedListener {
		
		public void streamSpeedChanged(int streamType, int newSpeed) {
			TestLog
					.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Inside streamSpeedChanged()");
			TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] streamType: " + streamType + "newSpeed: " + newSpeed);

			if(streamType == StreamType.RB_PLAYBACK){
				
				if (isLivePaused && (newSpeed == 0)) {
					TestLog
							.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Paused on RB");
					TestLog
							.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Setting speed to 1000");
					try {
						streamManager.getStream().setSpeed(1000);
						isRBPlayBackStarted = true;
					} catch (InvalidParameterException e) {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Set speed failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Set speed or get Stream failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
					}
			
					TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Wait for pauseplay");
					stall(PIPSuite.LIVE_PAUSE_PLAY_STALL_TIME);
					
				} else {
					TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Paused on RB failed");
					setResult(FAIL);
				}
				
				if (isRBPlayBackStarted && (newSpeed == 1000)) {
					TestLog
							.info("[StreamSpeedListenerImpl][streamSpeedChanged()] PlayBack on RB");
					TestLog
							.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Setting speed to 2000");
					try {
						streamManager.getStream().setSpeed(2000);
						isRBFastForwardStarted = true;
					} catch (InvalidParameterException e) {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
					}
			
					TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Wait for FastForward");
					stall(PIPSuite.LIVE_PAUSE_PLAY_STALL_TIME);
					
				} else {
					TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] PlayBack on RB failed");
					setResult(FAIL);
				}
				
				
				if (isRBFastForwardStarted && (newSpeed == 2000)) {
					TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] FastForward on RB");
					try {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Get PIP PlayerContext");
						playerContextafterRBPause = playerContextManager.getContext(pipContextId);
					} catch (PlayerContextException e) {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Get Context failed. PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
					}
					if(PIPSuite.comparePlayerContexts(playerContextbeforeRBPause, playerContextafterRBPause)){
						setResult(PASS);
						stall(0);
					} else {
						setResult(FAIL);
					}
					
				} else {
					TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] FastForward on RB failed");
					setResult(FAIL);
				}
				
				
			} else {
				setResult(FAIL);
			}
			
			
			TestLog
					.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Exit from streamSpeedChanged()");
		}
		
	}
	
}
