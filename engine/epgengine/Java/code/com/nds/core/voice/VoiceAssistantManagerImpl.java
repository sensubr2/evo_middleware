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
 *  File Name           :  VoiceAssistantManagerImpl.java
 *  Author              :  Vishweshwara 
 *  Originated          :
 *
 *************************************************************************************/
//[FEATURE_VOICE_ASSISTANT_START]//
package com.nds.core.voice;
import com.nds.epg.appbase.JNI;


public class VoiceAssistantManagerImpl extends VoiceAssistantManager {

	/*
	 * Constant for indicating the INVALID Handler.
	 */
	protected static final int INVALID_HANDLER = 0;

	private VoiceAssistantHandler voiceAssistantHandler = null;

	
	/**
     * Autonomous Voice AssistatantHandler
     */
    private class VoiceAssistantHandler {
        private VoiceAssistantListener listener = null;


        /**
         * Call back method for the native layer
         *
         */
        public void notifyVoiceAssistantCommand() {                     
            VoiceCommandAction action = null;           

            /* Create the VoiceCommandParam object and initialize */
            VoiceCommandParam[] param = new VoiceCommandParam[0];
            final int numParam = natGetNumVoiceAssistantCommandListParam();
            
            if (numParam > 0) {
                param = new VoiceCommandParam[numParam];
                for (int i = 0; i < numParam; i++) {
                    param[i] = new VoiceCommandParamImpl();
                }
            }

            /* Fill the VoiceCommandAction object */
            action = new VoiceCommandActionImpl(param);
            
            final int ret = natFillVoiceAssistantCommandActionInfo(action);
                    
            listener.onVoiceAssistantCommand(action);
         }

        /**
         * Default constructor for VoiceAssistantHandler.
         *
         */
        public VoiceAssistantHandler() {
        }

        public void addVoiceAssistantListener(final VoiceAssistantListener listener) {
            natSetVoiceAssistantCommandCallback(voiceAssistantHandler);
            this.listener = listener;
        }

        public void removeVoiceAssistantListener(final VoiceAssistantListener listener) {
            this.listener = null;
            natSetVoiceAssistantCommandCallback(null);
            voiceAssistantHandler = null;
        }
    }

    /**
     * @see VoiceAssistantManager for more information.
     */
    public void addVoiceAssistantListener(final VoiceAssistantListener listener) {
        if(listener == null)
        {
            throw new NullPointerException();
        }
        else if(voiceAssistantHandler != null)
        {
            throw new IllegalArgumentException("Invalid listener object");
        }
        voiceAssistantHandler = new VoiceAssistantHandler();
        voiceAssistantHandler.addVoiceAssistantListener(listener);
    }

    /**
     * @see VoiceAssistantManager for more information.
     */
    public void removeVoiceAssistantListener(final VoiceAssistantListener listener) {
        if(listener == null)
        {
            throw new NullPointerException();
        }
        else if(voiceAssistantHandler == null)
        {
            throw new IllegalArgumentException("Invalid listener object");
        }
        voiceAssistantHandler.removeVoiceAssistantListener(listener);
    }

    private static native void natSetVoiceAssistantCommandCallback(
                    VoiceAssistantHandler voiceAssistantHandler);

	private native int natGetNumVoiceAssistantCommandListParam();
	
	private native int natFillVoiceAssistantCommandActionInfo(VoiceCommandAction action);
					
}
//[FEATURE_VOICE_ASSISTANT_END]//