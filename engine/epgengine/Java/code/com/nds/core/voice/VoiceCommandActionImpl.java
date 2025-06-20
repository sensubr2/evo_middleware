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
 *  File Name           :  VoiceCommandActionImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

public class VoiceCommandActionImpl implements VoiceCommandAction {
	private VoiceCommandParam[] paramList;
	private String language;
	private String name;
	private String parameter;
	private int actionType;
	private int type;
	private int keyCode;

	protected VoiceCommandActionImpl(VoiceCommandParam[] param) {
		actionType = ACTION_TYPE_VOICE_COMMAND;
		type = TYPE_KEY;
		keyCode = 0;
		this.language = null;
		this.name = null;
		this.parameter = null;
		this.paramList = param;
	}

	public int getActionType() {
		return actionType;
	}

	public int getType() {
		return type;
	}

	public int getEventCode() {
		return keyCode;
	}

	public String getName() {
		return name;
	}

	public String getParameter() {
		return parameter;
	}

	public VoiceCommandParam[] getParam() {
		return paramList;
	}

	public String getLanguage() {
		return language;
	}
}
