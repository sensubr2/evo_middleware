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
 *  File Name           :  VoiceAssistantManager.java
 *  Author              :  Vishweshwara
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_VOICE_ASSISTANT_START]//
import com.nds.core.voice.VoiceAssistantManagerImpl;
//[FEATURE_VOICE_ASSISTANT_END]//

/**
 * <code>VoiceAssistantManager</code> class abstracts voice assistant related
 * functionalities
 *
 * @see VoiceRecognitionListener
 *
 */
public abstract class VoiceAssistantManager {
	/*
	 * Instance of ASRManager
	 */
	private static VoiceAssistantManager _Instance = null;

	public static final boolean featureEnabled = true;

	/*
	 * Protected constructor
	 */
	protected VoiceAssistantManager() {
		/* Default constructor */
	}

	/**
	 * <code>VoiceAssistantManager</code> class is a singleton, so do not allow
	 * access to constructor but do offer a <code>getInstance()</code> method.
	 *
	 *
	 * @return The instance of <code>VoiceAssistantManager</code>.
	 */

	public static VoiceAssistantManager getInstance() {
//[FEATURE_VOICE_ASSISTANT_START]//
        if(featureEnabled){
            if (_Instance == null) {
                _Instance = new VoiceAssistantManagerImpl();
            }
            return _Instance;
        }else
//[FEATURE_VOICE_ASSISTANT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_VOICE_ASSISTANT);
        }
    }

	
	/**
     * Method to add the listener, which notify voice data.
     *
     * @param listener
     *            callback object to notify the voice response.
     *
     * @throws NullPointerException
     *            throw NullPointerException If listener is null.
     *
     * @throws IllegalArgumentException
     *            throw IllegalArgumentException If listener is registered more than once.
     *
     */
    public abstract void addVoiceAssistantListener(VoiceAssistantListener listener)
                        throws NullPointerException, IllegalArgumentException;

    /**
     * Method to remove the listener, not to notify response.
     *
     * @param listener
     *            The listener to remove from the list
     *
     * @throws NullPointerException
     *            throw NullPointerException If listener is null.
     *
     * @throws IllegalArgumentException
     *            throw IllegalArgumentException If listener does not exist.
     *
     */
    public abstract void removeVoiceAssistantListener(VoiceAssistantListener listener)
                        throws NullPointerException, IllegalArgumentException;
}
