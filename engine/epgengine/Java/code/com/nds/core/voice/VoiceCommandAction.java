/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.voice
 *  File Name           :  VoiceCommandAction.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <p>
 * <code>VoiceCommandAction</code> interface holds the command action received
 * for the corresponding voice text.
 * </p>
 *
 */
public interface VoiceCommandAction extends Action {

	/** Voice command Actions */

	/**
	 * Voice command Action to TUNE to specified service.
	 */
	public static final int TUNE = 0x101;

	/**
	 * Voice command Action to invoke PIP window.
	 */
	public static final int PIP = 0x102;

	/**
	 * Voice command Action to invoke Side By Side (SBS) window.
	 */
	public static final int SBS = 0x103;

	/**
	 * Voice command Action to perform Swap functionality on PIP window.
	 */
	public static final int SWAP = 0x104;

	/**
	 * Voice command Action to launch Screen/EPG menu.
	 */
	public static final int SCREEN = 0x105;

	/**
	 * Voice command Action to show VOD classification.
	 */
	public static final int CLASSIFICATION = 0x106;

	/**
	 * Voice command Action to perform search of given string.
	 */
	public static final int SEARCH = 0x107;

	/**
	 * Voice command Action to perform start over functionality.
	 */
	public static final int START_OVER = 0x108;

	/**
	 * Voice command Action to perform Jump on the current play back.
	 */
	public static final int JUMP = 0x109;

	/**
	 * Voice command Action to play next episode on the current VOD play back.
	 */
	public static final int NEXT_EPISODE = 0x10A;

	/**
	 * Voice command Action to restart/play from start of current play back.
	 */
	public static final int REPLAY = 0x10B;
	
	/**
	 * Voice command Action to skip Intro/Summary/Credit windows during PDL play back.
	 */
	public static final int SKIP_WINDOW = 0x10C;
	
	/**
	 * Key action, Application has to perform RCU functionality
	 */
	public static final int TYPE_KEY = 0x01;

	/**
	 * Command action, Application has to perform specified voice command
	 * functionality
	 */
	public static final int TYPE_COMMAND = 0x02;

	/**
	 * Method to specify the type of the action to be performed. <br>
	 * 
	 * The action can be of command action or key action.
	 * 
	 * @return any of {@link #TYPE_KEY} or {@link #TYPE_COMMAND}
	 */
	public int getType();

	/**
	 * Get the key code associated with the command action.<br>
	 * 
	 * It can be RCU keys (Core4xEventCodes) for {@link #getType()} as
	 * {@link #TYPE_KEY} or <br>
	 * Virtual keys (voice command actions) for {@link #getType()} as
	 * {@link #TYPE_COMMAND}.
	 * 
	 * @see Core4xEventCodes
	 * @return Core4xEventCodes for RCU keys or any of the below <br>
	 *         voice command actions.<br>
	 *         {@link #TUNE},<br>
	 *         {@link #PIP},<br>
	 *         {@link #SBS},<br>
	 *         {@link #SWAP},<br>
	 *         {@link #SCREEN},<br>
	 *         {@link #CLASSIFICATION}, <br>
	 *         {@link #SEARCH}, <br>
	 *         {@link #START_OVER},<br>
	 *         {@link #JUMP},<br>
	 *         {@link #NEXT_EPISODE},<br>
	 *         {@link #REPLAY},<br>
	 *         {@link #SKIP_WINDOW}
	 */
	public int getEventCode();

	/**
	 * Method to get the Voice Command Action name received.
	 * 
	 * @return voice command String
	 */
	public String getName();

	/**
	 * Method to get the parameters specific to voice command actions.
	 * 
	 * Example: "speed~5000" on getting Fast Forward key (EV_IR_KEY_FF).
	 * 
	 * <b>Note:</b> Empty string will be returned if action doesn't have
	 * additional parameters.
	 * 
	 * @return voice command parameters string.
	 */
	public String getParameter();

	/**
	 * Method to get the list of voice command result parameter associated with
	 * the action.<br>
	 * 
	 * This is the result list, which contain DVB Event, DVB Service, Recorded
	 * Event (XTV Event), VOD content.
	 * 
	 * array length will be zero for the action which doesn't have result list.
	 * 
	 * @return array of VoiceCommandParam
	 */
	public VoiceCommandParam[] getParam();
	
	/**
	* Method to get the voice command language used by server.
	*
	* @return string {@link ISO639Lang} Language.
	*/
	public String getLanguage();
}
