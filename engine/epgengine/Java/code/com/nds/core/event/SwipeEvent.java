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
 *  File Name           :  SwipeEvent.java
 *  Author              :  Sunil Sasanapuri
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.event;

/**
 * A class of the generic GestureEvent object that provides functionality
 * specific to swipe event.
 * 
 * @see GestureEventListener#handleGestureEvent
 */
public class SwipeEvent implements GestureEvent {
	/**
	 * Indicates left direction of swipe event
	 */
	public static final int DIR_LEFT = 0x00;

	/**
	 * Indicates right direction of swipe event
	 */
	public static final int DIR_RIGHT = 0x01;

	/**
	 * Indicates up direction of swipe event
	 */
	public static final int DIR_UP = 0x02;

	/**
	 * Indicates down direction of swipe event
	 */
	public static final int DIR_DOWN = 0x03;

	/**
	 * Indicates diagnal right up direction of swipe event
	 */
	public static final int DIR_DIAGNAL_RIGHT_UP = 0x04;

	/**
	 * Indicates diagnal right down direction of swipe event
	 */
	public static final int DIR_DIAGNAL_RIGHT_DOWN = 0x05;

	/**
	 * Indicates diagnal left up direction of swipe event
	 */
	public static final int DIR_DIAGNAL_LEFT_UP = 0x06;

	/**
	 * Indicates diagnal left down direction of swipe event
	 */
	public static final int DIR_DIAGNAL_LEFT_DOWN = 0x07;

	/**
	 * Indicates low speed of swipe event
	 */
	public static final int SPEED_LOW = 0x00;

	/**
	 * Indicates medium speed of swipe event
	 */
	public static final int SPEED_MEDIUM = 0x01;

	/**
	 * Indicates high speed of swipe event
	 */
	public static final int SPEED_HIGH = 0x02;

	/**
	 * The direction that this swipe event has been generated.
	 */
	private int direction;

	/**
	 * The direction that this swipe event has been generated.
	 */
	private int speed;

	/**
	 * The timestamp when the swipe event has been generated.
	 */
	private int timeStamp;

	public SwipeEvent(final int direction, final int speed, final int timeStamp) {
		this.direction = direction;
		this.speed = speed;
		this.timeStamp = timeStamp;
	}

	/**
	 * This method will return proper direction occurred due to swipe action.
	 * Possible values of direction is listed below <br>
	 * <ol>
	 * <li>{@link #DIR_LEFT}</li>
	 * <li>{@link #DIR_RIGHT}</li>
	 * <li>{@link #DIR_UP}</li>
	 * <li>{@link #DIR_DOWN}</li>
	 * <li>{@link #DIR_DIAGNAL_LEFT_UP}</li>
	 * <li>{@link #DIR_DIAGNAL_LEFT_DOWN}</li>
	 * <li>{@link #DIR_DIAGNAL_RIGHT_UP}</li>
	 * <li>{@link #DIR_DIAGNAL_RIGHT_DOWN}</li>
	 * </ol>
	 * 
	 * @return direction
	 */
	public int getDirection() {
		return direction;
	}

	/**
	 * This method will return proper speed occurred due to swipe action.
	 * Possible values of speed is listed below <br>
	 * <ol>
	 * <li>{@link #SPEED_LOW}</li>
	 * <li>{@link #SPEED_MEDIUM}</li>
	 * <li>{@link #SPEED_HIGH}</li>
	 * </ol>
	 * 
	 * @return speed
	 */
	public int getSpeed() {
		return speed;
	}

	/**
	 * This method will return time stamp when the swipe event has been
	 * generated.
	 * 
	 * @return timeStamp
	 */
	public int getTimeStamp() {
		return timeStamp;
	}

	/**
	 * This method will return type of the gesture event. Possible values for
	 * gesture event are
	 * <ol>
	 * <li>{@link #EVENT_TYPE_SWIPE}</li>
	 * </ol>
	 * 
	 * @return GestureEvent.EVENT_TYPE_SWIPE
	 */
	public int getType() {
		return GestureEvent.EVENT_TYPE_SWIPE;
	}
}
