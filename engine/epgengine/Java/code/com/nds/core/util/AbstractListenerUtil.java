/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine						*
 *  Task/Module Name    :  com.nds.core.util						*
 *  File Name           :  AbstractListenerUtil.java						*
 *  Author              :  Ajith J						*
 *  Originated          :  Ajith J						*
 *  Description         :  Interface that contains Engine listener utils.						*
 *								*
 *										*
 *******************************************************************************/

package com.nds.core.util;

import java.util.Vector;

/**
 *
 * This class contains the necessary utilities for the handler like, synchronize
 * the states of listeners, and retrieving the AbstractListener object which
 * holds the listener.
 *
 */
public class AbstractListenerUtil {

	/*
	 * Different state of Handler [Inner class which handle the call back from
	 * native]
	 */
	/**
	 * Handler state inactive indicate handler is NOT in notification context.
	 */
	public static final int STATE_INACTIVE = 0;
	/**
	 * Handler state active indicate handler is in notification context.
	 */
	public static final int STATE_ACTIVE = 1;
	/**
	 * Handler state dirty indicate during the notification context a listener
	 * is added removal/removed from the vector list.
	 */
	public static final int STATE_DIRTY = 2;

	/**
	 * This function need to be called after the notification process is over. <br>
	 * if the listenerState is
	 * {@link com.nds.core.util.AbstractListener#STATE_TO_ADD} <br>
	 * change the state to
	 * {@link com.nds.core.util.AbstractListener#STATE_ALIVE} <br>
	 * if listenerState is
	 * {@link com.nds.core.util.AbstractListener#STATE_TO_REMOVE} <br>
	 * remove the listener from the vector list.<br>
	 * After calling this function one should check for size of the vector and
	 * if it is zero need to nullify the native call back object
	 *
	 * @param notifyListenerList
	 *            vector array containing all the AbstractListener.
	 *
	 */
	public static void synchronize(Vector notifyListenerList) {

		for (int i = 0; i < notifyListenerList.size(); i++) {
			if (((AbstractListener) (notifyListenerList.elementAt(i)))
					.getState() == AbstractListener.STATE_TO_ADD) {
				((AbstractListener) (notifyListenerList.elementAt(i)))
						.setState(AbstractListener.STATE_ALIVE);
			} else if (((AbstractListener) (notifyListenerList.elementAt(i)))
					.getState() == AbstractListener.STATE_TO_REMOVE) {
				notifyListenerList.removeElement(notifyListenerList
						.elementAt(i));
				/*
				 * Adjusting loop index since when a vector is removed the other
				 * vectors below it will be shifted upwards.
				 */
				i--;
			}
		}
	}

	/**
	 * Goes through each vector element and returns the AbstractListener object
	 * which contains the passed listener
	 *
	 * @param notifyListenerList
	 *            vector array containing all the AbstractListener.
	 * @param listener
	 *            Listener object which need to be searched for in the list.
	 *
	 * @return AbstractListener if found AbstractListener, which holds the
	 *         passed listener, else null
	 */
	public static AbstractListener getAbstractListener(
			Vector notifyListenerList, Object listener) {

		AbstractListener obj = null;

		for (int i = 0; i < notifyListenerList.size(); i++) {

			obj = (AbstractListener) (notifyListenerList.elementAt(i));

			if (obj.getListener() == listener) {
				break;
			} else {
				obj = null;
			}
		}

		return obj;
	}

	/**
	 * Goes through each vector element and returns the AbstractListener object
	 * which contains the passed listener
	 *
	 * @param notifyListenerList
	 *            vector array containing all the AbstractListener.
	 * @param listener
	 *            Listener object which need to be searched for in the list.
	 * @param listenerPrivateData
	 *            Listener data which need to be searched for in the list.
	 *
	 * @return AbstractListener if found AbstractListener, which holds the
	 *         passed listener and privatedta, else null
	 */
	public static AbstractListener getAbstractListener(
			Vector notifyListenerList, Object listener, int listenerPrivateData) {

		AbstractListener obj = null;

		for (int i = 0; i < notifyListenerList.size(); i++) {

			obj = (AbstractListener) (notifyListenerList.elementAt(i));

			if ((obj.getListener() == listener) && (listenerPrivateData == obj.getListenerData())) {
				break;
			} else {
				obj = null;
			}
		}

		return obj;
	}
}
