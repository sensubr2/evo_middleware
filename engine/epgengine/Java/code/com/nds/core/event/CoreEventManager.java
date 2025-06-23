/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Krakatoa 2
 *  Task/Module Name    :  com.nds.core.event
 *  File Name           :  CoreEventManager.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.9  $$Author:   amits  $$Date:   Mar 02 2007 17:26:28  $
 *
 ******************************************************************************/

package com.nds.core.event;

import java.util.Vector;
import com.nds.epg.appbase.JNI;

/**
 * This class allows applications to register interest in CORE events. For most
 * purposes, applications should over-ride the keyDown method of a CoreApp. The
 * CORE event manager allows applications to register interest in events that
 * are not represented by the codes in java.awt.Event or com.nds.core.STBEvent.
 * 
 * @see com.nds.core.CoreApp#keyDown
 */
/*
 * Notes : 1. no order in which handlers are called. 2. routing is decided by
 * last listener to receive the event. 3. CoreMain registers an event listener
 * for the keyDown method
 */

public class CoreEventManager {
	/**
	 * Used to enable un-collapsed mode key handling. Where in Application will
	 * be getting key notification for each press, repeat and release.
	 */
	public static final int KEY_HANDLING_MODE_UNCOLLAPSED = 1;

	/**
	 * Used for Collapsed mode key handling. Where in Application will be
	 * getting collapsed key event. Depending upon the Application performance,
	 * Application may get press, repeat and release separately or all key
	 * events in collapsed format in a single key event
	 */
	public static final int KEY_HANDLING_MODE_COLLAPSED = 2;

	private static native void natAddListener(
			PrivateKeyListener private_listener, int[] events);

	private static native void natRemoveListener(
			PrivateKeyListener private_listener);

	private static native void natAddGestureEventHandler(
			GestureEventHandler listener);

	private static native void natRemoveGestureEventHandler(
			GestureEventHandler listener);

	private static native void natSetListenerReturnValue(boolean ret);

	private static native int natSetCollapsedKeyHandlingMode(
			int collapsedKeyMode);

	private static native int natGetCollapsedKeyHandlingMode();

	// use a vector to store all our private key listeners. Used when
	// un-registering as app
	// only knows about it's listener, not our private listener.
	private Vector listenersVector = new Vector();

	// use a vector to store all our gesture key handlers. Used when
	// un-registering as app
	// only knows about it's listener, not our private listener.
	private Vector gestureEventHandlersVector = new Vector();

	/*
	 * Registered with the native code by the EventManager. The native code
	 * calls the 1st method in this object which in turn fires off the app
	 * supplied event handler. This class is totally specific to the CORE event
	 * handling mechanism and the call-back mechanism in the VM. and should
	 * therefore not be used elsewhere.
	 */
	class PrivateKeyListener {

		protected CoreKeyEventListener appListener = null;
		protected int[] appKeyList = null;

		/*
		 * Called "magically" by native code. This method must be the first
		 * method defined in this class
		 */
		private void KeyPressed(final int key, final int lastReportTime,
				final int reportTime, final int keyType, final int keySource,
				final int totalRepeatCount, final int pendingRepeatCount,
				final int totalPressCount, final boolean isReleased) {

			// create a new CoreKeyEvent object
			final CoreKeyEvent cke = new CoreKeyEvent(key, lastReportTime,
					reportTime, keyType, keySource, totalRepeatCount,
					pendingRepeatCount, totalPressCount, isReleased);

			// call the event listener with the key event object
			boolean appRet;

			appRet = appListener.eventReceived(cke);
			// this keyPressed method cannot return a value to the native code,
			// so we must
			// use a special native method to set the return value. The native
			// code uses this
			// value to control event routing.
			natSetListenerReturnValue(appRet);
		}

		PrivateKeyListener(final int[] appKeyCodeList,
				final CoreKeyEventListener listener) {
			// prevent the KeyPressed() method from being pruned
			if (this == null) {
				KeyPressed(0, 0, 0, 0, 0, 0, 0, 0, false);
			}
			appListener = listener;
			appKeyList = appKeyCodeList;
		}
	}

	/*
	 * Returns null if the event with the respective listener exists. It depends
	 * upon the ignoreKeyCodeList flag that whether keyCodeEvents comparison is
	 * ignored.
	 */
	private PrivateKeyListener isAppKeyListenerExists(
			final int[] appKeyCodeList, final CoreKeyEventListener listener,
			final boolean ignoreKeyCodeList) {
		int vectorIndex = 0;
		PrivateKeyListener pkl = null;
		for (vectorIndex = 0; vectorIndex < listenersVector.size(); vectorIndex++) {
			pkl = (PrivateKeyListener) listenersVector.elementAt(vectorIndex);
			if ((pkl.appListener == listener)
					&& ((ignoreKeyCodeList == true) || (pkl.appKeyList == appKeyCodeList))) {
				break;
			}
		}

		if (vectorIndex == listenersVector.size()) {
			pkl = null;
		}

		return pkl;
	}

	/**
	 * Adds the specified event listener object to this event manager. The
	 * listener will be informed via its <code>eventReceived</code> method when
	 * any of the events listed in the <code>events</code> array occurs.
	 * 
	 * @param events
	 *            An array that holds all the event codes that this listener is
	 *            interested. Passing null for this parameter will cause the
	 *            listener to be notified for all key events.
	 * @param listener
	 *            The key event listener that will be notified when any of the
	 *            events listed in <code>events</code> occurs.
	 */
	public void addCoreKeyEventListener(final int[] events,
			final com.nds.core.event.CoreKeyEventListener listener) {
		if (listener != null) {
			PrivateKeyListener pkl = isAppKeyListenerExists(events, listener,
					false);
			if (pkl == null) {
				pkl = new PrivateKeyListener(events, listener);
				natAddListener(pkl, events);
				// protect the private key listener from GC. The app listener
				// will also be protected
				// as the private listener holds a reference to the app
				// listener.
				com.nds.lang.Persistent.setPersistent(pkl);
				listenersVector.addElement(pkl);
			}
		}
	}

	/**
	 * Removes the specified event listener object from this event manager.
	 * 
	 * @param listener
	 *            The key event listener to be removed.
	 */
	public void removeCoreKeyEventListener(
			final com.nds.core.event.CoreKeyEventListener listener) {
		PrivateKeyListener pkl = null;
		if (listener != null) {
			do {
				pkl = isAppKeyListenerExists(null, listener, true);
				if (pkl == null) {
					break;
				} else {
					natRemoveListener(pkl);
					// allow the private key listener (and the app listener too)
					// to be GC'd
					com.nds.lang.Persistent.clearPersistent(pkl);
					listenersVector.removeElement(pkl);
				}
			} while (true);
		}
	}

	/* private internal class to notify gesture event handling. */
	private class GestureEventHandler {
		/**
		 * holds the listeners for gesture event
		 */
		protected GestureEventListener appListener = null;

		/*
		 * Called "magically" by native code. This method must be the first
		 * method defined in this class
		 */
		private void notifyGestureEvent(final int gesture_type,
				final int direction, final int speed, final int timeStamp) {

			GestureEvent event = null;
			if (GestureEvent.EVENT_TYPE_SWIPE == gesture_type) {
				event = (GestureEvent) new SwipeEvent(direction, speed,
						timeStamp);
			}
			appListener.handleGestureEvent(event);
		}

		GestureEventHandler(final GestureEventListener listener) {
			// prevent the notifyGestureEvent() method from being pruned
			if (this == null) {
				notifyGestureEvent(0, 0, 0, 0);
			}
			appListener = listener;
		}
	}

	/**
	 * Returns null if the event with the respective listener exists.
	 */
	private GestureEventHandler isGestureEventListenerExists(
			final GestureEventListener listener) {
		int vectorIndex = 0;
		GestureEventHandler gestureHandler = null;
		for (vectorIndex = 0; vectorIndex < gestureEventHandlersVector.size(); vectorIndex++) {
			gestureHandler = (GestureEventHandler) gestureEventHandlersVector
					.elementAt(vectorIndex);
			if (gestureHandler.appListener == listener) {
				break;
			}
		}

		if (vectorIndex == gestureEventHandlersVector.size()) {
			gestureHandler = null;
		}

		return gestureHandler;
	}

	/**
	 * Adds the specified gesture event listener object to this event manager.
	 * The listener will be informed via its <code>handleGestureEvent</code>
	 * method when gesture event is occurred.
	 * 
	 * @param listener
	 *            The Gesture key event listener that will be notified when a
	 *            swipe key event occurs.
	 * 
	 */
	public void addGestureEventListener(final GestureEventListener listener) {
		if (listener != null) {
			GestureEventHandler gestureHandler = isGestureEventListenerExists(listener);
			if (gestureHandler == null) {
				gestureHandler = new GestureEventHandler(listener);
				natAddGestureEventHandler(gestureHandler);
				// protect the gesture event listener from GC. The app listener
				// will also be protected
				// as the gesture event listener holds a reference to the app
				// listener.
				com.nds.lang.Persistent.setPersistent(gestureHandler);
				gestureEventHandlersVector.addElement(gestureHandler);
			}
		}
	}

	/**
	 * Removes the specified gesture event listener object from this event
	 * manager.
	 * 
	 * @param listener
	 *            The gesture key event listener to be removed.
	 * 
	 */
	public void removeGestureEventListener(final GestureEventListener listener) {
		GestureEventHandler gestureHandler = null;
		if (listener != null) {
			do {
				gestureHandler = isGestureEventListenerExists(listener);
				if (gestureHandler == null) {
					break;
				} else {
					natRemoveGestureEventHandler(gestureHandler);
					// allow the gesture event listener (and the app listener
					// too)
					// to be GC'd
					com.nds.lang.Persistent.clearPersistent(gestureHandler);
					gestureEventHandlersVector.removeElement(gestureHandler);
				}
			} while (true);
		}
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/* Get the number of keyboards available */
	private static native int getNumKeyboards();

	/*
	 * Get the number of key->language mappings available for the current
	 * keyboard
	 */
	private static native int getNumKeyMappings();

	private static native String getKeyboardLanguage(int id);

	private static native String getKeyboardName(int id);

	/**
	 * Enquire on the keyboards registered in the system
	 * 
	 * @return An array of the available keyboard names
	 */
	public static String[] getKeyboardNames() {
		int i, num;
		num = getNumKeyboards();
		String[] ret = new String[num];
		for (i = 0; i < num; i++) {
			ret[i] = new String(getKeyboardName(i));
		}
		return ret;
	}

	/**
	 * Enquire on the languages supported by the currently selected keyboard
	 * 
	 * @return An array of ISO639 language names available as keyboard mappings
	 *         for the current keyboard
	 */
	public static String[] getKeyboardMappings() {
		int i, num;
		num = getNumKeyMappings();
		String[] ret = new String[num];
		for (i = 0; i < num; i++) {
			ret[i] = new String(getKeyboardLanguage(i));
		}
		return ret;
	}

	/* returns 0 if OK */
	private static native int natSelectKeyboard(String name);

	/* returns 0 if OK */
	private static native int natSelectKeyboardMapping(String language);

	/**
	 * Select a keyboard. The name must match exactly a name from the array of
	 * keyboard names returned by getKeyboardNames.
	 * 
	 * @param name
	 *            The user friendly name of the keyboard
	 * @throws UnsupportedKeyboardException
	 *             if the requested keyboard is unavailable.
	 */
	public static void selectKeyboard(final String name)
			throws UnsupportedKeyboardException {
		int ret;
		ret = natSelectKeyboard(name);
		if (ret != 0) {
			throw new UnsupportedKeyboardException();
		}
	}

	/**
	 * Select a keyboard mapping. The language must match exactly a name from
	 * the array of keyboard mappings returned by getKeyboardMappings.
	 * 
	 * @param language
	 *            The ISO639 3 character language code (e.g "eng")
	 * @throws UnsupportedKeyboardMappingException
	 *             if the requested keyboard map is unavailable.
	 */
	public static void selectKeyboardMapping(final String language)
			throws UnsupportedKeyboardMappingException {
		int ret;
		ret = natSelectKeyboardMapping(language);
		if (ret != 0) {
			throw new UnsupportedKeyboardMappingException();
		}
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Used when FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR is enabled. This API can be
	 * used to toggle between collapsed and uncollapsed mode of key handling.
	 * When collapsed mode is enabled Application will be getting a key
	 * notification with a CoreKeyEvent object. This object will provide details
	 * from last key event to APP to current key event like, - how many times a
	 * key was pressed. - how many times repeat happened & how many are pending
	 * to be processed by APP. Its APP responsibility whether to process the
	 * pending repeats or not. - is the key released or not - is the long key
	 * duration has expired and the key type is LONG
	 * 
	 * See the example below to understand how key CoreKeyEvent object will be
	 * filled in collapsed mode.
	 * 
	 * Key Down (notified to APP) ^ Repeat notified to UP notified to | Total
	 * repeat=2 Total repeat=2 | Repeat(Not notified Repeat(Not pending repeat=2
	 * pending repeat=0 | to APP, as APP is notified to APP press count=1 press
	 * count=1 | busy with processing as its still busy) released=FALSE
	 * released=TRUE | Key down) | Repeat Repeat Repeat UP | ^ ^ ^ ^ | | | | |
	 * |<-Repeat Latency->|<Repeat duration->|<Repeat duration->| | | | | | |
	 * '-----------------------------------------------------------------------'
	 * 
	 * If the mode is uncollapsed each key event will be posted to APP. But with
	 * this there can be key buffering issue. ie, even if APP is busy with
	 * processing first key event, each repeat will be notified after APP finish
	 * processing previous event. In this mode the same CoreKeyEvent will
	 * provided to APP, but with minimal information like, - total repeat - is
	 * long - is released
	 * 
	 * @Note: By default application should change the mode to uncollapsed mode
	 *        whenever ITV is launched and change it back to collapsed when ITV
	 *        exit happens depending upon application requirement.
	 * 
	 * @param mode
	 *            Possible value are,
	 * @link CoreEventManager#KEY_HANDLING_MODE_COLLAPSED
	 * @link CoreEventManager#KEY_HANDLING_MODE_UNCOLLAPSED
	 * 
	 * @throws UnsupportedOperationException
	 *             if the mode change operation failed.
	 * @throws IllegalArgumentException
	 *             if the mode set is wrong.
	 */
	public static void setCollapsedKeyHandlingMode(final int mode)
			throws UnsupportedOperationException {
		if ((mode != KEY_HANDLING_MODE_COLLAPSED)
				&& (mode != KEY_HANDLING_MODE_UNCOLLAPSED)) {
			throw new IllegalArgumentException();
		}

		if (natSetCollapsedKeyHandlingMode(mode) != JNI.OK) {
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * This API is used to find the current key handling mode
	 * 
	 * @return current key handling mode Possible value are,
	 * @link CoreEventManager#KEY_HANDLING_MODE_COLLAPSED
	 * @link CoreEventManager#KEY_HANDLING_MODE_UNCOLLAPSED
	 */
	public static int getCollapsedKeyHandlingMode() {
		return natGetCollapsedKeyHandlingMode();
	}

	/**
	 * Method can be called to enable or disable the enhanced key handling. This
	 * API has to be used with enable = false to disable the enhanced key
	 * handling and enable=true to enable the enhanced key handling.
	 * <p>
	 * If enhanced key handling is enable then application will get key type for
	 * all the key events. Key type will be one among
	 * {@link com.nds.core.event.CoreKeyEvent#KEY_TYPE_PRESSED},
	 * {@link com.nds.core.event.CoreKeyEvent#KEY_TYPE_RELEASE},
	 * {@link com.nds.core.event.CoreKeyEvent#KEY_TYPE_LONG},
	 * {@link com.nds.core.event.CoreKeyEvent#KEY_TYPE_REPEAT} Key type LONG and
	 * REPEAT will be reported only for the statically configured keys.
	 * </p>
	 * If enhanced key handling is not enabled application will get
	 * {@link com.nds.core.event.CoreKeyEvent#KEY_TYPE_PRESSED}for all the
	 * notified keys.
	 * 
	 * @param enable
	 *            True - to Enable the enhanced key handling.
	 *            <p>
	 *            False - to Disable the enhanced key handling.
	 *            </p>
	 * @throws UnsupportedKeyboardMappingException
	 *             if the change operation fails.
	 */
	public static void enableEnhancedKeyHandling(final boolean enable)
			throws UnsupportedKeyboardMappingException {
		if (natEnableEnhancedKeyHandling(enable) != 0) {
			throw new UnsupportedKeyboardMappingException();
		}
	}

	/**
	 * If Enhanced Key Feature (i.e. LONG/REPEAT keys) is enable then following
	 * API can be called to set the Enhanced key configuration for the given key
	 * code.To get the <code>EnhancedKeyConfig</code> object application needs
	 * to call {@link CoreEventManager#getEnhancedKeyConfig(int keyCode)}. Once
	 * Application has <code>EnhancedKeyConfig</code> object then set methods
	 * inside EnhancedKeyConfig object can be used to re-define the behavior of
	 * the associated key.This changes will be applicable till next boot-up.On
	 * every boot-up by default key configuration will be taken from client
	 * defined static configuration.
	 * 
	 * @param configObj
	 *            : {@link EnhancedKeyConfig}
	 * @throws NullPointerException
	 *             if configObj is null.
	 * @throws UnsupportedKeyboardMappingException
	 *             if set configuration operation fails.
	 */
	public static void setEnhancedKeyConfig(final EnhancedKeyConfig configObj)
			throws NullPointerException, UnsupportedKeyboardMappingException {
		if (configObj == null) {
			throw new NullPointerException();
		}
		if (natSetEnhancedKeyConfig(configObj) != 0) {
			throw new UnsupportedKeyboardMappingException();
		}
	}

	/**
	 * If Enhanced Key Feature (i.e. LONG/REPEAT keys) is enable then following
	 * API can be called to get the Enhanced key configuration for the given
	 * input key code.<br>
	 * API defined under <code>{@link EnhancedKeyConfig}</code> can be used to
	 * re-configure the attributes of the keys. <br>
	 * Use Case 1: For any enhanced key if application wants to re-define the
	 * key behavior (i.e <br>
	 * 1. change in KEY type long to repeat or repeat to long etc.<br>
	 * 2. Change the key duration.<br>
	 * )then first application needs to get EnhancedKeyConfig object using this
	 * api and application can set back the updated configuration using
	 * {@link CoreEventManager#setEnhancedKeyConfig(EnhancedKeyConfig)}<br>
	 * 
	 * Use Case 2: For any normal key (which is not configure as long/repeat key
	 * but configured as a normal key in default client configuration) if
	 * application wants to re-define the key behavior then below API will
	 * return the default EnhancedKeyConfig object.<br>
	 * 
	 * Use Case 3: change in latency duration is relevant for repeat key
	 * only.For long key it is always returned (0) from engine.
	 * 
	 * @param keyCode
	 *            : Key code value from {@link : CoreEventCodes}
	 * @return configObj {@link EnhancedKeyConfig} if get configuration
	 *         Operation success. null object(configObj),if get configuration
	 *         operation fails.
	 * @throws IllegalArgumentException
	 *             : If passed key code is not valid.
	 */
	public static EnhancedKeyConfig getEnhancedKeyConfig(final int keyCode)
			throws IllegalArgumentException {
		if (keyCode < 0) {
			throw new IllegalArgumentException();
		}
		EnhancedKeyConfig configObj = new EnhancedKeyConfig(keyCode);
		if (natGetEnhancedKeyConfig(configObj) != 0) {
			configObj = null;
		}
		return configObj;
	}

	/**
	 * If Enhanced Key Feature (i.e. LONG/REPEAT keys) is enable then following
	 * API can be called to reload the default key configuration map defined as
	 * per client requirement.<br>
	 * Use Case: If application alters any attribute of enhanced key and further
	 * wants to revert back to client specified default configuration then below
	 * API {@link CoreEventManager#reloadDefaultKeyConfigMap} will reload the
	 * default config map for all client specified enhanced keys.<br>
	 * 
	 * @throws UnsupportedKeyboardMappingException
	 *             if set configuration operation fails.
	 */
	public static void reLoadAllDefaultKeyConfig()
			throws UnsupportedKeyboardMappingException {
		if (natReloadAllDefaultKeyConfig() != 0) {
			throw new UnsupportedKeyboardMappingException();
		}
	}

	/**
	 * This API can be used to get the default configuration values of key
	 * repeat and latency period defined in client configuration. This API
	 * should only be used when Enhanced Key Feature is disabled and key repeat
	 * is handled by lower layer.
	 * 
	 * @return KeyConfig {@link KeyConfig}
	 * 
	 * @throws UnsupportedOperationException
	 *             If retrieval of repeat key duration and latency failed.
	 */
	public static KeyConfig getKeyConfig() throws UnsupportedOperationException {

		final KeyConfig keyConfig = new KeyConfig();
		if (natGetDefaultKeyConfig(keyConfig) != 0) {
			throw new UnsupportedOperationException();
		}
		return keyConfig;
	}

	/**
	 * This API should only be used when Enhanced Key Feature is disabled and
	 * key repeat is handled by SHIM. The following API can be called to set the
	 * key configuration repeat and latency duration with lower layer. To get
	 * the <code>KeyConfig</code> object application needs to call
	 * {@link CoreEventManager#getKeyConfig()}. Once Application has
	 * <code>KeyConfig</code> object then set methods inside KeyConfig object
	 * can be used to re-define key repeat duration and latency. This changes
	 * will be applicable till next boot-up.On every boot-up default key
	 * durations will be taken from client defined static configuration.
	 * 
	 * @param keyConfig
	 *            : {@link KeyConfig}
	 * @throws NullPointerException
	 *             if KeyConfig is null.
	 * @throws UnsupportedOperationException
	 *             if set configuration operation fails.
	 */
	public static void setKeyConfig(final KeyConfig keyConfig)
			throws UnsupportedOperationException, NullPointerException {

		if (keyConfig == null) {
			throw new NullPointerException();
		}
		if (natSetKeyConfig(keyConfig) != 0) {
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * The following API can be called to reload the default configuration as
	 * defined in client configuration. This API should only be used when
	 * Enhanced Key Feature is disabled.<br>
	 * This API should only be used when Enhanced Key Feature is disabled and
	 * key repeat is handled by lower layer. Use Case: If application alters any
	 * attribute of normal key config and further wants to revert back to client
	 * specified default configuration then below API
	 * {@link CoreEventManager#resetKeyConfigToDefault} will reload the default
	 * latency and repeat period.<br>
	 * 
	 * @throws UnsupportedOperationException
	 *             if reset configuration operation fails.
	 */
	public static void resetKeyConfig() throws UnsupportedOperationException {

		if (natResetKeyConfig() != 0) {
			throw new UnsupportedOperationException();
		}
	}

	/*
	 * This method can be called to get the enhanced key attributes for
	 * respective key code
	 * 
	 * @param : {@link EnhancedKeyConfig}
	 * 
	 * @return status OK if success, ERROR if Failure
	 */
	public static native int natGetEnhancedKeyConfig(EnhancedKeyConfig configObj);

	/*
	 * This method can be called to Set the enhanced key attributes for
	 * respective key code
	 * 
	 * @param configObj : {@link EnhancedKeyConfig}
	 * 
	 * @return status OK if success, Error if failure
	 */
	public static native int natSetEnhancedKeyConfig(EnhancedKeyConfig configObj);

	/*
	 * This method can be called to set the default key configuration for all
	 * enhanced keys
	 * 
	 * @param : {@link EnhancedKeyConfig}
	 * 
	 * @return status OK if success, ERROR if Failure
	 */
	public static native int natReloadAllDefaultKeyConfig();

	/**
	 * Translate a keyboard event
	 * 
	 * @param key
	 *            The keyboard key press event code
	 * @return The translated unicode character (0x0000 - 0xFFFF), or one of the
	 *         CoreEventCodes.EV_KEYBOARD_* action key codes.
	 *         <P>
	 *         For Fusion: translateKeyPress is not supported.
	 */
	public static native int translateKeyPress(int key);

	/**
	 * Method can be called to enable or disable the enhanced key handling. This
	 * API has to be used with enable = false to disable the enhanced key
	 * handling and enable=true to enable the enhanced key handling.
	 * 
	 * For Fusion: natEnableEnhancedKeyHandling is not available.
	 */
	public static native int natEnableEnhancedKeyHandling(boolean enable);

	private static native int natGetDefaultKeyConfig(KeyConfig keyConfig);

	private static native int natSetKeyConfig(KeyConfig keyConfig);

	private static native int natResetKeyConfig();
}