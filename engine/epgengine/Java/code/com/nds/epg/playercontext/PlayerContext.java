/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  PlayerContext.java                                   *
 *  Author              :  Ramanan M                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with content streams and           *
 *                          presentation for a particular context               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

import com.nds.epg.appbase.Locator;
import com.nds.epg.videoguard.VideoGuardMessage;

/**
 * <p>
 * PlayerContext manages the viewing of program content. PlayerContext allows
 * select any stream for live viewing or playback. The
 * {@link PlayerContext#getPlayer()} method provides a way to get the currently
 * active (decoding) stream for trick mode operations or for manipulating
 * different components of the stream like audio and subtitles. Notifications
 * for stream state, CA and Signal can be obtained by registering
 * PlayerContextStatusListener with the PlayerContext for a particular context.
 * </p>
 *  * <p>
 * <h4>Application need to follow below steps for perform live tune
 * <li>Application need to create {@link TuneParams}.</li>
 * <li>Set some property for TuneParams object Eg force tune.</li>
 * <li>Application need to create {@link AddOnRequest}.</li>
 * <li> Set some property for AddOnRequest Eg Switch Back config </li>
 * <li>Application shall start the live tune i.e.
 * {@link PlayerContext#select(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)}</li>
 * <li>Engine will notify application about the stream tune state once the
 * Successful tuning is done. </ol>
 * </h4>
 * </p>
 * 
 * <pre>
 * // If application want to Switch over notification , then it should explicitly add switch back configuration 
 * //  {@link SwitchBackAttribute} in AddonRequest object   
 * // register switch back Listener with Middle ware 
 * PlayerContext.addListener(PlayerContextStatusListener listener);
 * TuneParams tuneParams = new TuneParams();
 * //If application want force tune ,then it should enable explicitly 
 * tuneParams.enableForceTune();
 * AddOnRequest addOnRequest = new AddOnRequest();
 * SwitchBackAttribute switchBackAttribute = new SwitchBackAttribute();
 * // get the service locator for for tune.  
 * switchBackAttribute.setServiceLocator(locator);
 * addOnRequest.setAttributes(AddOnRequest.ATTRIBUTE_TYPE_SWITCH_OVER, switchBackAttribute);
 * //Application need to call tune method to watch a service and wait tune state notification
 * int tune = PlayerContext.select.(loc,tuneParams,addOnRequest);
 *
 * 
 * </pre>
 */
public interface PlayerContext {

    /**
     * This method can be used by the application either to tune to a live event
     * or playing back a content. <br>
     * <p>
     * LIVE TUNING :<br>
     * The live tuning to the Locator is performed asynchronously and will be
     * notified through <code>TuneStatusEvent</code> after this method has
     * returned successfully.
     * <p>
     * PLAYBACK :<br>
     * If the tune status returned is {@link TuneStatusEvent#TUNE_INITIATED} or
     * {@link TuneStatusEvent#TUNE_PENDING}, the application must wait to be
     * notified through
     * {@link com.nds.epg.playercontext.PlayerContextStatusListener} for stream
     * state status before proceeding further. For the selected content the
     * corresponding signal status, CA status and streaming states will be
     * notified through the common listener
     * {@link com.nds.epg.playercontext.PlayerContextStatusListener}
     * 
     * @param srcLocator
     *            the source for the selection, can be any type of stream.
     * 
	 * @param tuneParams
	 *            Tune property(force tune) need to set for service tune.
	 * 
	 * @param addOnRequest
	 *            Additional request to be handle along with the tune.
     *
     * @return for live Tune status (TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
     *
     * @return for others always TUNE_INITIATED/TUNE_PENDING
     * 
     * @throws IllegalArgumentException
     *             if the Parameter object are invalid
     * @throws PlayerContextException
     *             if unable to tune to the stream
     * @throws NullPointerException
     *             if null object is passed
     *             
     * @see com.nds.epg.stream.AddOnRequest
	 * @see com.nds.epg.stream.TuneParams
     */
	public int select(Locator srcLocator, TuneParams tuneParams, AddOnRequest addOnRequest)
			throws PlayerContextException;
	/**
	 * This method can be used by the application either to tune to a live event
	 * or playing back a content. <br>
	 * <p>
	 * LIVE TUNING :<br>
	 * The live tuning to the Locator is performed asynchronously and will be
	 * notified through <code>TuneStatusEvent</code> after this method has
	 * returned successfully.
	 * <p>
	 * PLAYBACK :<br>
	 * If the tune status returned is {@link TuneStatusEvent#TUNE_INITIATED} or
	 * {@link TuneStatusEvent#TUNE_PENDING}, the application must wait to be
	 * notified through
	 * {@link com.nds.epg.playercontext.PlayerContextStatusListener} for stream
	 * state status before proceeding further. For the selected content the
	 * corresponding signal status, CA status and streaming states will be
	 * notified through the common listener
	 * {@link com.nds.epg.playercontext.PlayerContextStatusListener}
	 * 
	 * @param srcLocator
	 *            the source for the selection, can be any type of stream.
	 * 
	 * @return for live Tune status (TUNE_INITIATED/TUNE_PENDING/TUNE_SKIPPED)
	 * @return for others always TUNE_INITIATED/TUNE_PENDING
	 * 
	 * @throws IllegalArgumentException
	 *             if the locator object is invalid
	 * @throws PlayerContextException
	 *             if unable to tune to the stream
	 * @throws NullPointerException
	 *             if null object is passed
	 */
    public int select(Locator srcLocator) throws PlayerContextException;

    /**
     * This method returns the context ID associated with the Player context
     * 
     * @return the context ID associated with the context
     */
    public int getContextID();

    /**
     * This method registers a listener for all the Player context related
     * notifications. All the status update and notifications on stream, CA and
     * signal status will be notified to the application through this listener.
     * 
     * @see com.nds.epg.playercontext.PlayerContextStatusListener
     * 
     * @param listener
     *            PlayerContextStatusListener object
     * @throws IllegalArgumentException
     *             if null object is passed
     */
    public void addListener(PlayerContextStatusListener listener);

    /**
     * This method removes the listeners registered for player context related
     * changes. All the status update on stream, CA and signal status will not
     * reach application after this.
     * 
     * @param listener
     *            PlayerContextStatusListener object
     * @throws IllegalArgumentException
     *             if null object is passed
     */
    public void removeListener(PlayerContextStatusListener listener);

    /**
     * Gets the active viewing stream (currently decoding stream). The active
     * stream could be of type LIVE, PLAYBACK, or REVIEW_BUFFER_PLAYBACK. NOTE:
     * Application should call this method to get a new instance of the player
     * subsequent to receiving a
     * {@link com.nds.epg.playercontext.StreamStateEvent#STARTED} notification.
     * 
     * @return the currently viewing stream player object
     * @throws PlayerContextException
     *             when getting the player has failed
     */
    public Player getPlayer() throws PlayerContextException;

    /**
     * Gets the current decoding locator object for this player context.
     * 
     * @return the Locator object
     * @throws PlayerContextException
     *             when getting the locator object has failed
     */
    public Locator getLocator() throws PlayerContextException;

    /**
     * This method gets the status of the current running
     * {@link com.nds.epg.stream.StreamComponentType StreamComponentType}. The
     * current stream may be live or it may be playing from disk.
     * 
     * @see com.nds.epg.stream.StreamComponentConstant
     * 
     * @param componentType
     *            The component type, for which we need to get the status.
     *            {@link com.nds.epg.stream.StreamComponentType
     *            StreamComponentType}
     * @return ComponentStatusEvent - the component status event Object.
     * @throws IllegalArgumentException
     *             when component type is invalid
     * @throws PlayerContextException
     *             If unable to get the component status
     */
    public ComponentStatusEvent getComponentStatus(int componentType)
            throws PlayerContextException;

    /**
     * Gets the current status of the context.
     * <p>
     * {@link com.nds.epg.playercontext.PlayerContextEvent PlayerContextEvent}
     * can be retrieved for the corresponding event type synchronously by this
     * method.
     * </p>
     * 
     * @param eventType
     *            event type can be the one defined in
     *            {@link com.nds.epg.playercontext.PlayerContextEventType}
     * @return PlayerContextEvent object for the given event type
     * @throws PlayerContextException
     *             If unable to get the current status
     */
    public PlayerContextEvent getCurrentStatus(int eventType)
            throws PlayerContextException;;

    /**
     * Returns if the player is in the context of primary context or not.
     * <p>
     * In the system only one context can be the primary and all the other
     * contexts are considered as secondary.
     * </p>
     * 
     * @return boolean value of context primary status
     */
    public boolean isPrimary();

    /**
     * Stop the current streaming and release all the resources allocated for
     * this streaming. The player object of the stream will become obsolete.
     * This method is asynchronous and the status is notified on completion
     * through {@link com.nds.epg.playercontext.PlayerContextStatusListener}.
     * After stop is called, all other API's of PlayerContext is valid, except
     * for any Player related API's.
     * 
     * @throws PlayerContextException
     *             when unable to stop the streaming
     */
    public void stop() throws PlayerContextException;

    /**
     * Gets all the control objects which are all valid for current player
     * context.
     * 
     * @return the array of PlayerContextControl object
     * @throws PlayerContextException
     *             when getting the control object has failed
     */
    public PlayerContextControl[] getControls() throws PlayerContextException;

    /**
     * Gets the requested context control object, which is valid for this
     * context.
     * 
     * @param controlType
     *            The type of the player context control following values are
     *            supported:
     *            {@link com.nds.epg.playercontext.PlayerContextControlType#VIDEO}
     * @return the PlayerContextControl object
     * @throws PlayerContextException
     *             when getting the control object has failed When requested
     *             control type is not valid for current context
     * @throws IllegalArgumentException
     *             if the cotnrolType value is invalid
     */
    public PlayerContextControl getControl(byte controlType)
            throws PlayerContextException;
    
	/**
	 * This method is used to temporarily override the CA restrictions for the
	 * current event, like blocked service or parental and spending limit.
	 * 
	 * @param userRestrictionMask
	 *            indicates which functionality needs to be overridden<br>
	 *            {@link com.nds.epg.videoguard.UserRestrictions}
	 * 
	 * @throws IllegalArgumentException
	 *             if the userRestrictionMask value is invalid. <br>
	 * 
	 * @throws PlayerContextException
	 *             when override operation is unsuccessful. <br>
	 * 
	 *             <b>NOTE:</b> Currently this method is implemented only for
	 *             <b> block </b> service with the below restrictions. <br>
	 *             1. Two minute timer will be applicable only for main window,
	 *             not for PIP context <br>
	 *             2. PIP context will be reset to block state on the following
	 *             operation. <br>
	 *             <li>Channel change</li>
	 *             <li>Dispose of PIP window</li>
	 *             <li>Card Removal</li> 
	 *             <li>Standby Exit</li>
	 */
	public void overrideUserRestrictions(int userRestrictionMask)
			throws PlayerContextException;

	/**
	 * Gets the Highest Priority Videguard Message Object. This Message Object
	 * will return the Highest Message Number, from Priority Compare between
	 * conext based event and system based event
	 * 
	 * @return {@link VideoGuardMessage} object
	 * @throws PlayerContextException
	 *             If the Get Method Fails.
	 */
	public VideoGuardMessage getHighestPriorityVideoguardMessage() throws PlayerContextException;

	/**
     * This interface is used to set the Zorder of PIP Plane over/higher OSD Plane.
     *
     * @param value,
     *	with value as true, pip plane zorder is set higher than OSD
     *	with value as false, default plane zorder is set
     *
     * @throws PlayerContextException
     *             If the return status is not true.
     */
    public void setZorderPipOverOSD(boolean value) throws PlayerContextException;
}