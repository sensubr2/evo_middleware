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
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

public class PIP_043_PlayBacPausekInMainAfterSwap extends TestCase {
	
	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	private PlayerContext pipPlayerContext = null;
	private PlayerContext mainPlayerContext = null;
	private PlayerContext playerContextbeforePBPause = null;
	private PlayerContext playerContextafterPBPause = null;
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	SystemManager systemManager = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private ContextSwapStatusListenerImpl swapListener = new ContextSwapStatusListenerImpl();
	private StreamStateListenerImpl streamStateListener = new StreamStateListenerImpl();
	private StreamSpeedListenerImpl streamSpeedListener = new StreamSpeedListenerImpl();
	
	//private RecordHelper recordHelper = null;
	
	
	private XTVEventFilter xtvEventFilter = null;
	private XTVEventList xtvEventList = null;
	private XTVEvent xtvEvent = null;
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
//	private boolean isRecorded = false;
	private boolean isPlayBackStarted = false;
	

	
	private int mainContextId = -1;
	private int pipContextId = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		systemManager = SystemManager.getInstance();
		
		try {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] Wait for Tune in main");
			stall(20*1000);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Inside execute()");
		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Ending time for: "+EPGTime.getUTCCurrentTime());
		if(isSwapped){
			

			try {
				TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Register Listener with StreamStateListener");
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
				
				//TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Add Listener with PlayerContext");
				//pipPlayerContext.addListener(listener);
				
				TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Request for System Status");
				systemManager.requestSystemStatus(SystemStatus.STREAM_STATE);
				
				
				TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Wait for Current status of main ");
				stall(10*1000);
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			}
			
			
		} else {
			TestLog.debug("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Swapping failed");
		}

		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] Inside unInit()");
		
		
		try {
			
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			if(isPlayBackStarted){
				
				TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(playerContextManager != null){
				
				TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] Remove Listener from Player Context");
				pipPlayerContext.removeListener(listener);
				
				if(isPIPTuned){
					TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] Stop PIP Player Context");
					pipPlayerContext.stop();
				}							
			}
			
			
		} catch (StreamException e1) {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] IllegalArgumetException : "+e.getMessage());
		}
		
		streamManager = null;
		systemManager = null;
		playerContextManager = null;
		playerContexts = null;
		mainPlayerContext = null;
		pipPlayerContext = null;
		listener = null;
		swapListener = null;
		
		TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][unInit()] Exit from unInit()");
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
							
						} else if (isSwapped){
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Success");
							setResult(PASS);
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
												
						try {
							//TestLog.info("[PIP_043_PlayBacPausekInMainAfterSwap][execute()] Register recordXtvEventListener");
							//recordHelper.registerRecordListener(null, recordXtvEventListenerImpl);
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Register Listener with StreamStateListener");
							streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Creating XtvEventFilter");
							xtvEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Set filter with record type");
							xtvEventFilter.setXTVFilterType(XTVFilterType.RECORD);
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Get xtvEventList");
							xtvEventList = (XTVEventList) XTVManager.getInstance().getXTVEventList(xtvEventFilter,XTVSortType.EVENT_START_TIME);
						
							
							TestLog.debug("[StreamStateListenerImpl][streamStateChanged()] xtvEventList size : " + xtvEventList.size());
							
							if (xtvEventList.size() > 0) {
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Get xtvEvent");
								xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
								
								// playback started
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Start playback");
								streamManager.playback((XTVEventLocator) xtvEvent.getEventLocator(), 0);
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Wait for playback");
								stall(PIPSuite.PLAYBACK_STALL_TIME);	
								
							}
							
						} catch (InvalidParameterException e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] InvalidParameterException:  "+e.getMessageId()+" : "+e.getMessage());
						} catch (BookingException e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] BookingException:  "+e.getMessageId()+" : "+e.getMessage());
						} catch (StreamException e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] StreamException:  "+e.getMessageId()+" : "+e.getMessage());
						} catch (Exception e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Exception:  "+e.getMessage());
						}
					}
					
				} else if(newState == StreamState.STREAM_STATE_STOPPED){
					
					TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Stream state stopped");
					isMainTuned = false;
					
				}
				
			} else if(streamType == StreamType.PLAYBACK){
				if(newState == StreamStateListener.STREAM_STARTED){
					
					if(isSwapped){
						try {
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Register Listener with StreamSpeedListener");
							streamManager.registerListener(StreamSpeedListener.STREAM_SPEED_LISTENER, streamSpeedListener);
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Setting speed to ZERO");
							streamManager.getStream().setSpeed(0);
							
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Wait for live pause");
							stall(PIPSuite.LIVE_PAUSE_STALL_TIME);
							
							TestLog.info("[StreamRBListenerImpl][streamStateChanged()] Get PIP PlayerContext");
							playerContextbeforePBPause = playerContextManager.getContext(pipContextId);
							
						} catch (InvalidParameterException e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
						} catch (StreamException e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
						} catch (PlayerContextException e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
						}
						
						isPlayBackStarted = true;
					}
					
				} else if(newState == StreamStateListener.STREAM_PAUSED){
					setResult(PASS);
					isPlayBackStarted = true;
				} else {
					setResult(FAIL);
				}
			} else {
				TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
				isMainTuned = false;
			}
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Is Main Status : "+isMainTuned);
			
			TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Exit from streamStateChanged()");
		}
		
	}
	
	class StreamSpeedListenerImpl implements StreamSpeedListener{
		
		public void streamSpeedChanged(int streamType, int newSpeed) {
			TestLog
					.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Inside streamSpeedChanged()");
			TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] streamType: " + streamType + "newSpeed: " + newSpeed);

			if(streamType == StreamType.PLAYBACK){
				
				if (newSpeed == 0) {
					TestLog
							.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Paused on PB");
					try {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Get PIP PlayerContext");
						playerContextafterPBPause = playerContextManager.getContext(pipContextId);
					} catch (PlayerContextException e) {
						TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
					}
					if(PIPSuite.comparePlayerContexts(playerContextbeforePBPause, playerContextafterPBPause)){
						setResult(PASS);
						stall(0);
					} else {
						setResult(FAIL);
					}
					
				} else {
					TestLog.info("[StreamSpeedListenerImpl][streamSpeedChanged()] Paused on PB failed");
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
