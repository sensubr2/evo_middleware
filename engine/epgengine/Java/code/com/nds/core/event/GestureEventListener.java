/****************************************************************************
 *  Copyright (c) 2014  : Cisco Systems Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.event
 *  File Name           :  GestureKeyEventListener.java
 *  Author              :  Sunil Sasanapuri
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.event;

/**
 * Applications should implement this interface to create a gesture key event
 * listener.
 */
public interface GestureEventListener {
	/**
	 * An application object that implements this interface must provide an
	 * implementation of this method. The method will be called whenever any of
	 * the events that the listener registered interest in occurs.
	 * 
	 * @param event
	 *            The instance of Gesture event type that has occurred. Gesture
	 *            event can be of swipe/tap/double-tap/flip etc.
	 *            {@link GestureEvent}
	 */
	public void handleGestureEvent(GestureEvent event);
}
