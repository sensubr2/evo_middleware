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
 *  File Name           :  VoiceAssistantListener.java
 *  Author              :  Vishweshwara
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <p>
 * <code>VoiceAssistantListener</code> interface is used to handle voice
 * assistant response 
 * </p>
 *
 */
public interface VoiceAssistantListener {

	/**
	 * Callback method through which engine notifies the application about the
	 * voice command response details.
	 *
	 * @param response
	 *            <code>VoiceCommandAction</code> object that holds voice
	 *            command details.<br>
	 */
	public void onVoiceAssistantCommand(VoiceCommandAction action);
}
