/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        		:  NDS Core EPG Engine
 *  Task/Module Name    	:  com.nds.core.util
 *  File Name           		:  DebugControl.java
 *  Author              			:  Ravisa
 *  Originated          		:
 *  Description			:
 *
 ******************************************************************************/
package com.nds.core.util;

import com.nds.core.event.CoreEventCodes;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.buildconfig.BuildConfig;

/**
 * This class <code>DebugControl</code> is for Controlling the XDEBUG OSD at
 * runtime. XDEBUG allows dynamic configuration of the component to allow debug
 * messages to be directed to desired destination. Also, it supports choosing
 * the level of debug messages etc. XDEBUG makes configuration UI development
 * easy by providing native menu management and control. Application just
 * displays the string given by XDEBUG without knowing what it contains. For the
 * end user the string presents a text based menu asking user to interact using
 * remote control or front panel keys. Once any key is pressed then the same
 * needs to be forwarded to XDEBUG component for it to take an action and update
 * the display string as necessary. Application shall show the display string
 * received from XDEBUG after each event. When back key is pressed application
 * shall clear OSD and stop interacting with XDEBUG component.
 *
 */
public class DebugControl {

	 private static DebugControl _debugControl = null;

//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//

            /** OSD will be stored in this string. */
	private String displayString = null;

	/** Num of lines OSD can show. */
	private int numOfLines = 0;

	/** length of line in characters OSD can show. */
	private int charsPerLine = 0;
	
	/** List of FeatureConfig Objects */
	private static FeatureConfigList configList = null;

//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//

	/**
	 * private constructor, object can be obtained through {@link #getInstance
	 * getInstance} method only.
	 */
	private DebugControl() {
	}

	/**
	 * This method creates an instance of the DebugControl.
	 *
	 * @return An Instance of the DebugControl - subsequent calls to this method
	 *         will return the same instance
	 * @throws FeatureNotSupportedException
	 *             In case FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT is not defined or build is not debug build.
	 */
	public static DebugControl getInstance() {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			if (_debugControl == null) {
				_debugControl = new DebugControl();
			}
			return _debugControl;
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	/**
	 * This method is to initialize the XDEBUG Runtime, this method needs to be
	 * called first to get the first display OSD. after that all the key pressed
	 * by user should be passed with {@link #processKeyEvent processKeyEvent}.
	 *
	 * @param numOfLines
	 *            number of lines that EPG can show in one screen.
	 *
	 * @param charsPerLine
	 *            length of OSD in character EPG can show in one line.
	 *
	 * @throws FeatureNotSupportedException
	 *             In case FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT is not defined or build is not debug build.
	 */
	public void init(int numOfLines, int charsPerLine) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			this.numOfLines = numOfLines;
			this.charsPerLine = charsPerLine;

			/*need to call the natgetDebugOSD with blue key for initialization. */
			displayString = natgetDebugOSD(CoreEventCodes.EV_IR_KEY_BLUE,
					numOfLines, charsPerLine);
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	/**
	 * This method will forward the key pressed by the user to XDEBUG for
	 * processing.
	 *
	 * @param keyValue
	 *            Key pressed by the user. valid key codes are
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_ZERO
	 *            EV_IR_KEY_ZERO} to
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_NINE
	 *            EV_IR_KEY_NINE},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_UP
	 *            EV_IR_KEY_UP},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_DOWN
	 *            EV_IR_KEY_DOWN},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_RIGHT
	 *            EV_IR_KEY_RIGHT},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_LEFT
	 *            EV_IR_KEY_LEFT},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_SELECT
	 *            EV_IR_KEY_SELECT},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_INFO
	 *            EV_IR_KEY_INFO},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_PAUSE
	 *            EV_IR_KEY_PAUSE},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_FF
	 *            EV_IR_KEY_FF},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_REW
	 *            EV_IR_KEY_REW},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_RED
	 *            EV_IR_KEY_RED},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_GREEN
	 *            EV_IR_KEY_GREEN},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_YELLOW
	 *            EV_IR_KEY_YELLOW},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_BLUE
	 *            EV_IR_KEY_BLUE},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_CHANNEL_UP
	 *            EV_IR_KEY_CHANNEL_UP},
	 *            {@link com.nds.core.event.CoreEventCodes#EV_IR_KEY_CHANNEL_DOWN
	 *            EV_IR_KEY_CHANNEL_DOWN} all the Front panel keys corresponding
	 *            to above key codes are valid. This method will not process any
	 *            invalid key.
	 *
	 * @throws FeatureNotSupportedException
	 *             In case FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT is not defined or build is not debug build.
	 * @see com.nds.core.event.CoreEventCodes
	 */
	public void processKeyEvent(int keyValue) {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			displayString = natgetDebugOSD(keyValue, numOfLines, charsPerLine);
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	/**
	 * This method returns the string to be displayed on OSD. This method should
	 * be called by application after calling {@link #init init} or
	 * {@link #processKeyEvent processKeyEvent} to get the string and display it
	 * on OSD.
	 *
	 * @return Returns the String to display on OSD. this will return null if invalid key is passed in
	 * {@link #processKeyEvent processKeyEvent}
	 *
	 * @throws FeatureNotSupportedException
	 *             In case FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT is not defined or build is not debug build.
	 */
	public String getDisplayString() {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			return displayString;
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

	/**
	 * This method returns the feature config list. This method should
	 * be called by application after calling {@link #init init} 
	 * to get the list of feature names and states and display it
	 * on menu.
	 *
	 * @return Returns the FeatureConfigList to display feature name and state on menu.
	 *
	 * @throws FeatureNotSupportedException
	 *             In case FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT is not defined or build is not debug build.
	 */
	public FeatureConfigList getFeatureConfigList() {
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
		if (BuildConfig.IS_DEBUG_BUILD) {
			if (configList == null) {	
				try {
					configList = new FeatureConfigList();
				} catch (ObjectNotCreatedException e) {
					e.printStackTrace();
				}
			}		
			return configList;
		} else
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT);
		}
	}

//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//
	private static native String natgetDebugOSD(int keyValue, int maxNumLines,
			int maxLineLength);
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
}
