package com.nds.epg.system;

import java.util.Hashtable;
import com.nds.core.event.CoreKeyEvent;
import com.nds.core.pluggable.device.Device;
import com.nds.epg.rtctimer.RTCTimer;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.ServiceLocator;
//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_START]// 
import com.nds.epg.system.remoteaction.RemoteActionDataEvent;
//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_END]//

import com.nds.epg.xtvsi.rcm.ConflictInfo;

/**
 * <code> ITVTransitionInfo </code>Interface to provide information related with itv Transition.
 * <p>
 * This interface provides APIs to retrieve the information which Engine gets from Other applications and
 * can be used in EPG.
 * </p>
 */


public interface ITVTransitionInfo {

	/**
	 * This API will get the event locator given by interactive application while
	 * exiting the interactive for booking.
	 *
	 * @throws TransitionException
	 *             If locator is not available for the Itv transition.
	 */
	public abstract EventLocator getInteractiveBookingLocator()
		throws TransitionException;

	/**
	 * This API will get the xtv event locator of the reminder event which
	 * caused the interactive exit.
	 * <p>
	 * This method should be called after exiting from ITV and if the ITV exit
	 * reason code is REMINDER_AUTO_TUNE or REMINDER
	 * </p>
	 *
	 * @throws TransitionException
	 *             If locator is not available for the Itv transition.
	 */
	public abstract EventLocator getNotifiedReminderEventLocator()
		throws TransitionException;

	/**
	 * Gets the PPC info which was notified when interactive application was
	 * exited
	 * <p>
	 * This method should be called after exiting from ITV and if the ITV exit
	 * reason code is ITV_EXIT_REASON_PPC
	 * </p>
	 *
	 * @throws TransitionException
	 *             If data is not available.
	 */
	public PPCInfo getNotifiedPPCInfo() throws TransitionException;

	/**
	 * This API will set the previously watche dservice details from JEPG
	 * while exiting the interactive. iApp will tune to this service when
	 * return key is pressed on iApp.
	 *
	 * @throws TransitionException
	 *             If locator is not available for the Itv transition.
	 */
	public abstract void setPrevWatchedServiceLocator(ServiceLocator serviceLocator)
		throws TransitionException;

	/**
	 * If there is a Itv Transition happened,This function will return a service locator so that Application can tune to
	 * that service.
	 * @throws TransitionException
	 */

	public DVBServiceLocator getForceTuneServiceLocator()
		throws TransitionException;
	/**
	 * If there is a Itv Transition happened, this function will return Data2Ird
	 * EPG data Hashtable which contain the key value pair of subaction type and
	 * the payload which is byte array.
	 * 
	 * @return a Hashtable which has action type as key and value as payload
	 *         which bytearray.
	 * 
	 * @throws TransitionException
	 *             if unable to get the data2IRD EPG data
	 * 
	 */
	public Hashtable getData2IRDEPGData() throws TransitionException;

	/**
	 * This method returns the conflict info object when the ITV exit reason
	 * code is CONFLICT.
	 *
	 * @deprecated Use {@link #getConflictEvent()} in case of application uses
	 *             unified resource conflict interfaces from package {@link
	 *             com.nds.epg.rcm.*}.
	 * 
	 * @return ConflictInfo object which contains
	 *         <p>
	 *         Conflict Identifier - Identifier to conflict
	 *         </p>
	 *         <p>
	 *         Conflict Type - Type of conflcit and
	 *         </p>
	 *         Conflict Reason - Reason for the conflict
	 *
	 * @throws TransitionException
	 *             if unable to get the conflcit info
	 *             <p>
	 *             See com.nds.epg.xtvsi.rcm.ConflictInfo for conflict
	 *             information object.
	 *             </p>
	 *             <p>
	 *             See com.nds.epg.xtvsi.rcm.ConflictType for conflict Types.
	 *             </p>
	 *             See com.nds.epg.xtvsi.rcm.ConflictReason for conflict Reasons
	 */
	public abstract ConflictInfo getConflictInfo() throws TransitionException;

//[FEATURE_UNIFIED_CONFLICT_HANDLING_START]//
	/**
	 * This method returns the run time conflict event object when the ITV exit
	 * reason code is CONFLICT.
	 * 
	 * @return Object of the type {@link com.nds.epg.rcm.ConflictEvent} which
	 *         contains
	 *         <p>
	 *         Initiator - Identifier to conflict.
	 *         </p>
	 *         <p>
	 *         Conflict Type - Type of conflict and
	 *         </p>
	 *         Conflict notification type - conflict open or resolved
	 * 
	 * @throws TransitionException
	 *             if unable to get the conflict event
	 *             <p>
	 * @See {@link com.nds.epg.rcm.ConflictEvent} for conflict event object.
	 * 
	 */
	public abstract Object getConflictEvent() throws TransitionException;
//[FEATURE_UNIFIED_CONFLICT_HANDLING_END]//
	/**
	 * This API returns the device information object when the ITV exit reason
	 * code is
	 * {@link com.nds.epg.system.ITVExitReasonCode#THERMAL_STATE_CHANGE}
	 *
	 * @return DeviceStatusInfo which contains device Type, deviceID,
	 * status Mode and current Status.
	 *
	 * @throws TransitionException
	 *             if device information is not available.
	 */
	public DeviceStatusInfo getDeviceStatusInfo() throws TransitionException;

	/**
	 * This API returns the reason for itv Exit, whether it happened on key press or other system event
	 * like Autostandby or Thermal state change etc.
	 *
	 * see com.nds.epg.system.ITVExitReasonCode for reason code values
	 *
	 * @return ITV exit reason code.
	 */
	public abstract int getITVExitReasonCode();
	
    /**
     * This API returns the exit status code what iTV application has passed
     * during its exit by using the API {@link System#exit(int)}. It will help
     * EPG to take an action based on the exit status code iTV passed during the
     * exit.
     * 
     * @return iTv exit status code.
     */
    public abstract int getITVExitStatusCode();

	/**
	 * This API returns the KEY EVENT CODE that caused ITV to exit.
	 *
  	 * @return ITV exit key code.
  	 *
	 * @throws TransitionException
	 *		If key code is queried for non key events (other than key press) like
	 *		THERMAL_STATE_CHANGE, CONFLICT etc.
	 */
	public abstract CoreKeyEvent getITVExitKeyCode()
		throws TransitionException;

	/**
	 * This API returns TRUE if iTV Url trigger pending,FALSE otherwise
	 *
  	 * @return TRUE/FALSE
  	 *
	 */
	public boolean IsITVUrlTriggerPending();

	/**
	* Check if the reset EMM was received
	*/
	public boolean IsResetRequestPending();

	/**
	 * This method returns the CallerIDDetailsInfo object
	 *
  	 @return CallerIDDetailsInfo object which contains
	 *         <p>
	 *         sessionTag - Session ID
	 *         </p>
	 *         <p>
	 *         mesageTime - Time of Call
	 *         </p>
	 *         name - Name of the Caller
	 *         </p>
  	 *	   <p>
	 *         number - Number of the Caller
	 *         </p>
	 *         <p>
	 *         flags - Flags
	 *         </p>
	 */

	public CallerIDDetailsInfo getCallerIDDetails();

	/**
	 * This method returns the ModemLineStatusInfo object
	 *
  	 @return ModemLineStatusInfo object which contains
	 *         <p>
	 *         lineStatus - Modem Line Status
	 *         </p>
	 *         <p>
	 *         sessionTag  - Session ID
	 *         </p>
	 */
	public ModemLineStatusInfo getModemLineStatusInfo();

	/**
	 * This method returns the device object, If there is a ITV Transition
	 * happened because of ITV_EXIT_REASON_DEVICE_ATTACHED/
	 * ITV_EXIT_REASON_DEVICE_DETACHED exit reason code.
	 *
	 * @throws TransitionException
	 *             if call happens without any ITV transition.
	 * @return Device object
	 */
	public Device getDevice() throws TransitionException;

    /**
     * This API returns the MULTI KEY combination that caused ITV to exit. API should
     * be called after checking ITV is exited by EV_FP_KEY_MULTI.
     *
     * @return MULTI KEY combination for last pressed EV_FP_KEY_MULTI key
     * or 0 if no key is pressed. This is mask of the all keys which
     * have been pressed.
     * e.g. to extract the keys from this mask one can use this following approach.
     *            if ((keyCombination & FP_POWER) != 0) {
     *               // Standby key pressed
     *            }
     *            if ((keyCombination & FP_GUIDE) != 0) {
     *               // Guid key pressed
     *            }
     */
    public abstract int getMultiKeyCombination();

//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_START]//
	/**
	 * This API returns the RemoteActionDataEvent object, which contains the
	 * source, either Panorama agent or Companion device, and the action which
	 * has been request by the source, which has caused the exit of interactive
	 * application. This API has to be used only in case of exit of interactive
	 * application when the ITV exit reason code is
	 * {@link ITVExitReasonCode#REMOTE_ACTION}
	 *
	 * @return RemoteActionDataEvent object
	 */
	public abstract RemoteActionDataEvent getRemoteActionData();
//[FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT_END]//

	/**
	 * Method to know if the display language has been changed via EMM when EPG
	 * was inactive. Once read the value will be reset to false.
	 * 
	 * @return true/false stating whether the display language has been changed
	 *         or not
	 */
	public abstract boolean isDisplayLanguageChanged();
	
	/**
	 * Method to get Real time clock timer which has expired
	 * @throws TransitionException
	 *             if timer information not available.
	 */
	public abstract RTCTimer getRTCTimer() throws TransitionException;
	
}

