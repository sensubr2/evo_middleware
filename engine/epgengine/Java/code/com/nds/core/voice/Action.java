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
 *  File Name           :  Action.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <code>Action</code> provides interface to application for getting the
 * action parameters.
 *
 */
public interface Action {
	/**
	 * Action type constant  for search.
	 */
	public static final int ACTION_TYPE_SEARCH = 1;

	/**
	 * Action type constant  for search.
	 */
	public static final int ACTION_TYPE_VOICE_COMMAND = 2;

	/**
	 * Method to get action type, based on action type application has to type
	 * cast to <code>Action</code> object.
	 *
	 * Supported action types and corresponding action objects are
	 * {@link #ACTION_TYPE_SEARCH} - {@link SearchAction} <br>
	 * {@link #ACTION_TYPE_VOICE_COMMAND} - {@link VoiceCommandAction}
	 *
	 * @return
	 */
	public int getActionType();
}
