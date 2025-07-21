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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;


public class PIP_032_SwapAfterParentelLockClearInMain  extends TestCase implements StreamStateListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	private PlayerContext pipPlayerContext = null;
	private PlayerContext mainPlayerContext = null;
	private Locator pipServiceLocator = null;

	
	private VideoGuardManager videoGuardManager = null;
	private DVBService service = null;
	
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	private CAStatusListenerImpl caListener = new CAStatusListenerImpl();
	private ContextSwapStatusListenerImpl swapListener = new ContextSwapStatusListenerImpl();
	
	byte[] password = new byte[4];
	
	private boolean isFirstTimeMainTuned = false;
	private boolean isCAPasswordEntered = false;
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	private boolean isBlocked = false;
	private boolean isCAMessageCleared = false;
	private boolean isFirstTimePIPTuned = false;
	
	boolean passwordVerify = false;
	boolean overrideRestriction = false;
	
	private int pipContextId = -1;
	private int mainContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Inside init()");
		
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();
		
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		
		
		try {
			
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Tune in Main");
			service = (DVBService) PIPSuite.getService(0);
			streamManager.tune(service.getServiceLocator());
						
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Wait for tune in main");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][execute()] Inside execute()");
		
		if(isCAMessageCleared){
			
			try {
				TestLog.info("[PIP_022_SwapWindows][execute()] Swap context");
				playerContextManager.swapContext(mainPlayerContext, pipPlayerContext, swapListener);
			} catch (PlayerContextException e) {
				TestLog.info("[SwappingWindows][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
			} catch(IllegalArgumentException e){
				TestLog.info("[SwappingWindows][execute()] IllegalArgumentException : "+e.getMessage());
			}
			
			stall(30*1000);
			
		}
		
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] Inside unInit()");
		
		try {
			
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] De Register CAStatusListener");
			VideoGuardManager.getInstance().deRegisterCAStatusListener(caListener);
			
			if(isMainTuned){
				TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] Stop stream");
				streamManager.getStream().stop();
			}
			
			if(isBlocked){
				TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] Remove all Blocked Services");
				PIPSuite.removeBlockedServices();
			}
						
			if(pipPlayerContext != null){
				
				TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] Remove Listener from Player Context");
				pipPlayerContext.removeListener(listener);
				
				if(isPIPTuned){
					TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] Stop PIP Player Context");
					pipPlayerContext.stop();
				}
												
			}
				
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		}	
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;
		videoGuardManager = null;
		service = null;
		password = null;
		
		  
		
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][unInit()] Exit from unInit()");
	}
	
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			StreamStateEvent streamStateEvent = null;
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()){
				
				case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
					streamStateEvent = (StreamStateEvent) playerContextEvent;
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
					
					if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
						
						if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
							isPIPTuned = true;
							if(!isFirstTimePIPTuned){
								
								isFirstTimePIPTuned = true;
								try {
									
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get MainPlayerContext");
									mainPlayerContext = playerContextManager.getContext(mainContextId);
									
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get PipPlayerContext");
									pipPlayerContext = playerContextManager.getContext(pipContextId); 
									
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Register CAStatusListener with VideoGuardManager");
									videoGuardManager.registerCAStatusListener(caListener);
									
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Blocking Service ");
									isBlocked = PIPSuite.blockService(service);
									
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is Blocked Status : "+isBlocked);
									
									if(isBlocked){
										TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Tune to BlockedService in Main");
										streamManager.tune(service.getServiceLocator(),true);
									}
									
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Wait for tune to blocked service");
									stall(PIPSuite.BLOCKED_CHANNEL_TUNE_STALL_TIME);
									
								} catch (InvalidLocatorException e) {
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
								} catch (StreamException e) {
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
								} catch (InvalidParameterException e) {
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
								} catch (PlayerContextException e) {
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()]PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
								}	
								
							}
							
						} else if (streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED){
							isPIPTuned = false;
						}
						
					}
									
					break;
				
				default:
					break;
			
			} 
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP Tuned Status : "+isPIPTuned);
						
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}
	
	class CAStatusListenerImpl implements CAStatusListener{

		public void caStatusChange(CAStatus caStatus, int purchaseStatus,
				EventLocator eventLocator, int notificationType) {

			TestLog
					.info("[CAStatusListenerImpl][caStatusChange()] Inside caStatusChange()");
			
			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got caStatusChange Callback : " + notificationType);

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] Current Channel Number : "+ service.getServiceChannelNumber());

			TestLog
					.info("[CAStatusListenerImpl][caStatusChange()] Get CAMessage");
			CAMessage caMsg = caStatus.getCAMessage();

			TestLog.info("[CAStatusListenerImpl][caStatusChange()] CA Message Number : " + caMsg.getNumber());

			switch (caMsg.getNumber()) {
			case CAMessage.CHANNEL_BLOCKED:
				
				if(!isCAPasswordEntered){
					isCAPasswordEntered = true;
					TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got CA Status as Channel Blocked");
					//setResult(PASS);
					try {
						//password = PIPSuite.PASSWORD;

						password[0] = 0;
						password[1] = 0;
						password[2] = 0;
						password[3] = 0;
						
						passwordVerify = videoGuardManager.verifyPassword(password);

						TestLog.info("[CAStatusListenerImpl][caStatusChange()] PasswordVerify = " + passwordVerify);

						if (passwordVerify) {

							overrideRestriction = videoGuardManager.overrideUserRestrictions(UserRestrictions.BLOCKED_SERVICE_MASK);
							
							TestLog.info("[CAStatusListenerImpl][caStatusChange()] OverrideRestriction = "+ overrideRestriction);
						} else {
							TestLog.info("[CAStatusListenerImpl][caStatusChange()] Invalid Password : Testcase failed");
							setResult(FAIL);
						}

					} catch (Exception e) {

						TestLog.info("[CAStatusListenerImpl][caStatusChange()] ERR: General Exception: "+ e.getMessage());
						setResult(FAIL);
					}
					
				}
				
				
				break;
				
			case CAMessage.CLEAR:
				TestLog.info("[CAStatusListenerImpl][caStatusChange()] Got CA Status as Clear , OverRideRestriction : "+overrideRestriction);
				
				if (overrideRestriction) {
					TestLog.info("[CAStatusListenerImpl][caStatusChange()] CAMessage as CLEAR");
					isCAMessageCleared = true;
					
					TestLog.info("[CAStatusListenerImpl][caStatusChange()] Clear waiting time");
					stall(0);
				} else {
					isCAMessageCleared = false;
				}
				break;
				
			default:
				break;
			}
			
			TestLog
					.info("[CAStatusListenerImpl][caStatusChange()] Exit from caStatusChange()");
		
			
		}
		
	}
	
	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][streamStateChanged()] Inside streamStateChanged()");
	    
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		
		if(streamType == StreamType.LIVE){
			
			if(newState == StreamStateEvent.STREAM_STATE_STARTED){

				if(!isFirstTimeMainTuned){
					
					isMainTuned = true;
					//isTuned = true;
					TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Create playerContextManager");
					//create MainWindow Context
					try {
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
						
						//create PIP context
						for(int index = 0; index < playerContexts.length; index++){
							
							playerContext = playerContexts[index];
							
							if(!playerContext.isPrimary()){
								TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Add Listener with PIP PlayerContext");
								playerContext.addListener(listener);
								pipContextId = playerContext.getContextID();
								TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] PIP ContextId : "+pipContextId);
								//break;
							} else {
								mainContextId = playerContext.getContextID();
								TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Main ContextId : "+mainContextId);
							}
						}
						
						TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Tune to Locator in PIP Window");
						pipServiceLocator = PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL);
						playerContext.select(pipServiceLocator);
						
						TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Wait for Tune in PIP");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_022_SwapWindows][streamStateChanged()] Get Player Context Failed");
						}
					}
					
					isFirstTimeMainTuned = true;
					
				}
				
				
				
			
			} else if (newState == StreamStateEvent.STREAM_STATE_STOPPED){
				isPIPTuned = false;
			}
			
		}
			
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][streamStateChanged()] Is Main Tuned Status : "+isMainTuned);	
		TestLog.info("[PIP_032_SwapAfterParentelLockClearInMain][streamStateChanged()] Exit from streamStateChanged()");
		
	
		
	}

	class ContextSwapStatusListenerImpl implements ContextSwapStatusListener{
		
		public void notifySwapStatus(int swapStatus) {
			Locator locator = null;
			DVBServiceLocator dvbServiceLocator = null;
			System.out.println("babu : inside notifySwapStatus");
			System.out.println("babu : inside notifySwapStatus : swapStatus : "  + swapStatus);
			TestLog
					.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Inside notifySwapStatus()");

			TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Swapping Status : "+swapStatus);

			if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_SUCCESS){
				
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
									setResult(PASS);
									//break;
								} else {
									setResult(FAIL);
								}
							} catch (InvalidLocatorException e) {
								TestLog
										.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
							}
							
						} else {
							TestLog.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Invalid locator : "+locator);
						}
						
					} else if(!playerContext.isPrimary()){
						
						pipPlayerContext = playerContext;
						TestLog
								.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] PlayerContextId : "+playerContext.getContextID());
						
					}
					
				}
				
			} else if(swapStatus == ContextSwapStatusListener.SWAP_STATUS_FAILURE){
				setResult(FAIL);
			}

			TestLog
				.info("[ContextSwapStatusListenerImpl][notifySwapStatus()] Exit from notifySwapStatus()");
		}
	}
	
}