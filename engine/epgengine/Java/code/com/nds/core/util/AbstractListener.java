/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  AbstractListener.java
 *  Author              :  Ajith J
 *  Originated          :  Ajith J
 *  Description         :  Interface for Engine Listener.
 *
 *
 *******************************************************************************/

package com.nds.core.util;

/**
 *
 * Whenever EPG registers a listener, EPGE need to create an object of
 * AbstractListener and hold the listener in this object. This class maintains
 * different states for the registered listeners and identify which all
 * listeners are in active state. This class also implements basic
 * functionalities for getting and setting the states.
 *
 * Note: This is class for internal use and should not be used by
 * EPG/iAPP developers.
 */
public class AbstractListener {

	/* Listener object */
	private Object listener;

	/* Holds the state of the listener */
	private int listenerState;

	/* Holds listener private data */
	private int listenerData;

	/* Different state of listener */
	/**
	 * Listener state added indicate listener is added successfully. Any
	 * listener with this state will get all the call back notifications.
	 */
	public static final int STATE_ALIVE = 1;
	/**
	 * Listener state to add indicate listener is to be activated in vector once
	 * call back is over. This state will be updated for the listeners those are
	 * being added in call back context.
	 */
	public static final int STATE_TO_ADD = 2;
	/**
	 * Listener state to remove indicate listener is to be removed from vector
	 * once call back is over. This state will be updated for the listeners
	 * those are being requested for removal in call back context.
	 */
	public static final int STATE_TO_REMOVE = 3;

	/**
	 * Constructor of AbstractListener
	 *
	 * @param listener
	 *            Object passed by EPG for listener notification
	 * @param newState
	 *            Provides the state of listener
	 *
	 */
	public AbstractListener(Object listener, int newState) {
		this.listener = listener;
		this.listenerState = newState;
	}

	/**
	 * Constructor of AbstractListener
	 *
	 * @param listener
	 *            Object passed by EPG for listener notification
	 * @param newState
	 *            Provides the state of listener
	 * @param listenerPrivateData
	 *            Data private to listener, if any, can be added here
	 *
	 */
	public AbstractListener(Object listener, int newState,
			int listenerPrivateData) {
		this.listener = listener;
		this.listenerState = newState;
		this.listenerData = listenerPrivateData;
	}

	/**
	 * Changes the state of the listener to the new value passed
	 *
	 * @param newState
	 *            new listener state
	 *
	 */
	public void setState(int newState) {
		this.listenerState = newState;
	}

	/**
	 * Provides the current listener state
	 *
	 * @return int current listener state.
	 */
	public int getState() {
		return this.listenerState;
	}

	/**
	 * Retrieves the listener object.
	 *
	 * @return object listener object.
	 */
	public Object getListener() {
		return this.listener;
	}

	/**
	 * Retrieves the listener specific data.
	 *
	 * @return Listener private data.
	 */
	public int getListenerData() {
		return this.listenerData;
	}

	/**
	 * Changes the private data of the listener to the new value passed
	 * 
	 * @param listenerData
	 *            new listener private data
	 */
	public void setListenerData(int listenerData) {
		this.listenerData = listenerData;
	}
}
