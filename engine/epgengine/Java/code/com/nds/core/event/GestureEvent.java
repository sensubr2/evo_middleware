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
 *  File Name           :  GestureEvent.java
 *  Author              :  Sunil Sasanapuri
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.event;

/**
 * The base interface for events within the Gesture Event model. Classes
 * implement this to add extra information for specific gesture event types.
 */
public interface GestureEvent {
	/**
	 * Indicates gesture event is of type Swipe
	 */
	public static final int EVENT_TYPE_SWIPE = 0x01;

	/**
	 * This method will return type of the gesture event. Possible values for
	 * gesture event are
	 * <ol>
	 * <li>{@link #EVENT_TYPE_SWIPE}</li>
	 * </ol>
	 *
	 * @return gestureEventType
	 */
	public int getType();

	/**
	 * This method will return time stamp when the gesture event is generated.
	 *
	 * @return timeStamp
	 */
	public int getTimeStamp();
}
