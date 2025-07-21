package com.nds.droid.app.testcases.PIP;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.BlockedChannelStatusEvent;
import com.nds.epg.playercontext.ContextSwapStatusListener;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemStatus;
import com.nds.epg.videoguard.CAMessage;

public class PIP_052_TuneBlockedServiceinPIPAfterSwap   extends TestCase {
	
	private StreamManager streamManager = null;
	private SystemManager systemManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	private PlayerContext pipPlayerContext = null;
	private PlayerContext mainPlayerContext = null;
	private Locator pipServiceLocator = null;
	private Locator mainServiceLocator = null;
	
	private DVBService service = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private ContextSwapStatusListenerImpl swapListener = new ContextSwapStatusListenerImpl();
	private StreamStateListenerImpl streamStateListener = new StreamStateListenerImpl();
	
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isSwapped = false;
	private boolean isMainFirstTuned = false;
	private boolean isPIPFirstTuned = false;
	
	
	
	private int mainContextId = -1;
	private int pipContextId = -1;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] Inside init()");
		
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] Get SystemManager");
		systemManager = SystemManager.getInstance();
		
		try {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			mainServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] Tune in Main");
			streamManager.tune(mainServiceLocator);
						
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] Wait for Tune in main");
			stall(20*1000);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Inside execute()");
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Ending time for: "+EPGTime.getUTCCurrentTime());
		if(isSwapped){
			
			try {
				System.out.println("[PIP_040_TuneBlockedServiceinMainAfterSwap][execute()] Register Listener with StreamStateListener");
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
				
				//System.out.println("[PIP_040_TuneBlockedServiceinMainAfterSwap][execute()] Add Listener with PlayerContext");
				//pipPlayerContext.addListener(listener);
				
				System.out.println("[PIP_040_TuneBlockedServiceinMainAfterSwap][execute()] Request for System Status");
				systemManager.requestSystemStatus(SystemStatus.STREAM_STATE);
				
				
				System.out.println("[PIP_040_TuneBlockedServiceinMainAfterSwap][execute()] Wait for Current status of main ");
				stall(10*1000);
				
			} catch (InvalidParameterException e) {
				System.out.println("[PIP_040_TuneBlockedServiceinMainAfterSwap][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			}
			
			/*try {
				
				TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Register Listener with StreamStateListener");
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
				
				TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Add PIP PlayerContext Listener");
				pipPlayerContext.addListener(listener);
				
				service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
				
				if(PIPSuite.blockService(service)){
					
					TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Tune to Locator in PIP Window");
					pipPlayerContext.select(service.getServiceLocator());
					
					TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Wait for tune in PIP");
					stall(PIPSuite.TUNE_STALL_TIME);	
					
				}				
				
			} catch (InvalidParameterException e) {
				TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
			} catch (PlayerContextException e) {
				if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
					TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Operation failed");
				}
			}*/
			 
			stall(PIPSuite.TUNE_STALL_TIME);
			
		} else {
			TestLog.debug("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Swapping failed");
		}

		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] Inside unInit()");
		
		try {
			
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, streamStateListener);
			
			if(isMainTuned){
				
				TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] Stop stream");
				streamManager.getStream().stop(); 
															
			}
			
			if(pipPlayerContext != null){
				
				TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] Remove Listener from Player Context");
				pipPlayerContext.removeListener(listener);
				
				if(isPIPTuned){
					TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] Stop PIP Player Context");
					pipPlayerContext.stop();
				}			
							
			}
			
		} catch (StreamException e1) {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] StreamException : "+e1.getMessageId()+" : "+ e1.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] IllegalArgumetException : "+e.getMessage());
		}
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		mainPlayerContext = null;
		pipPlayerContext = null;
		listener = null;
		swapListener = null;
		
		TestLog.info("[PIP_052_TuneBlockedServiceinPIPAfterSwap][unInit()] Exit from unInit()");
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
						
						if(!isPIPFirstTuned){
							
							isPIPFirstTuned = true;
							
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
			
			case PlayerContextEventType.EVENT_TYPE_BLOCKED_CHANNEL_STATUS:
				
				BlockedChannelStatusEvent blockedChannelStatusEvent = (BlockedChannelStatusEvent) playerContextEvent;
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] BlockedChannelStatusEvent Type : "+blockedChannelStatusEvent.getType());

				CAMessage caMsg = blockedChannelStatusEvent.getCAMessage();

				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] CA Message Number : " + caMsg.getNumber());

				if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got CA Status as Channel Blocked");
					setResult(PASS);
				} else {
					setResult(FAIL);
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
						
						TestLog
								.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Get pipContextId : "+playerContext.getContextID());
						pipContextId = playerContext.getContextID();
						pipPlayerContext = playerContext;
						TestLog
								.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Remove PIP PlayerContext Listener");
						pipPlayerContext.removeListener(listener);
					}
					
				}
				
			} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
				setResult(FAIL);
			}
			
			stall(40*1000);
			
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
					if(!isSwapped && !isMainFirstTuned){

						isMainFirstTuned = true;
						
						System.out.println("[StreamStateListenerImpl][streamStateChanged()] Get PlaterContext Manager");
						playerContextManager = PlayerContextManager.getInstance();
						
						System.out.println("[StreamStateListenerImpl][streamStateChanged()] Create playerContextManager");
						//create MainWindow Context
						try {
							playerContexts = playerContextManager.getContext();
							System.out.println("[StreamStateListenerImpl][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
							
							//create PIP context
							for(int index = 0; index < playerContexts.length; index++){
								
								playerContext = playerContexts[index];
								
								if(!playerContext.isPrimary()){
									System.out.println("[StreamStateListenerImpl][streamStateChanged()] Add Listener with PIP PlayerContext");
									playerContext.addListener(listener);
									pipContextId = playerContext.getContextID();
									System.out.println("[StreamStateListenerImpl][streamStateChanged()] PIP ContextId : "+pipContextId);
									//break;
								} else {
									mainContextId = playerContext.getContextID();
									System.out.println("[StreamStateListenerImpl][streamStateChanged()] Main ContextId : "+mainContextId);
								}
							}
							
							System.out.println("[StreamStateListenerImpl][streamStateChanged()] Tune to Locator in PIP Window");
							pipServiceLocator = PIPSuite.getService(PIPSuite.PIP_CHANNEL).getServiceLocator();
							playerContext.select(pipServiceLocator);
							
							System.out.println("[StreamStateListenerImpl][streamStateChanged()] Wait for 2 Secs");
							stall(PIPSuite.TUNE_STALL_TIME);
							
						} catch (PlayerContextException e) {
							
							System.out.println("[StreamStateListenerImpl][streamStateChanged()] PlayerContextException : "+e.getMessageId() +" : "+e.getMessage());
							
						}
						
					} else if (isSwapped){
						System.out.println("[StreamStateListenerImpl][streamStateChanged()] Success");
												
						try {
							TestLog.info("[StreamStateListenerImpl][execute()] Add PIP PlayerContext Listener");
							pipPlayerContext.addListener(listener);
							
							service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
							
							if(PIPSuite.blockService(service)){
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Tune to Locator in PIP Window");
								pipPlayerContext.select(service.getServiceLocator());
								
								TestLog.info("[StreamStateListenerImpl][streamStateChanged()] Wait for tune in PIP");
								stall(PIPSuite.TUNE_STALL_TIME);	
								
							}
							
						} catch (PlayerContextException e) {
							TestLog.info("[StreamStateListenerImpl][streamStateChanged()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
						}
						 
						stall(PIPSuite.TUNE_STALL_TIME);
						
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
	
	
}
