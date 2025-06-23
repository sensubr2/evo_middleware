/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.karaokeManager             		*
 *  File Name           :  KaraokeManager.java		     	        				 	*
 *  Author              :  briju mohan                          	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  KaraokeManager for managing karaoke functionalities		                    		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */


package com.nds.core.karaokeManager;

import com.nds.core.pluggable.device.audiodevice.AudioDevice;
import com.nds.core.FeatureNotSupportedException;

/**
 * The <code>KaraokeManager</code> is a singleton class that represents
 * all karaoke functionalities
 */
public class KaraokeManager{

	/**
	 * Instance of KaraokeManager class
	 */
//[FEATURE_KARAOKE_START]//
	private static KaraokeManager _instance;
//[FEATURE_KARAOKE_END]//

	/** constructor */
	private KaraokeManager()
	{
	}

	/**
	 * This is used to retrieves the singleton KaraokeManager instance
	 *
	 * @return the instance of the KaraokeManager class.
	 *         <p>
	 *         Note: subsequent calls to this method will return the same
	 *         instance
	 *         </p>
	 */
	public static KaraokeManager getInstance()
	{
//[FEATURE_KARAOKE_START]//
		if(FeatureNotSupportedException.featureEnabled)
		{
			if (_instance == null) {
				_instance = new KaraokeManager();
			}
			return _instance;
		}
		else
//[FEATURE_KARAOKE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_KARAOKE);
		}
	}

	/**
	 * Method to Set the PCM player weight to be mixed with the audio decoder
	 * output at the audio mixer level
	 *
	 * @param audioDevObj
	 *		{@link com.nds.core.pluggable.device.audiodevice.AudioDevice} object recieved with the
	 *      	{@link com.nds.core.pluggable.device.DeviceConnectionListener} notification
	 * @param pcmPlayerConfigObj
	 * 		{@link com.nds.core.karaokeManager.PcmPlayerConfig} object with
	 *            the weight of the pcm player output to be heard configured.
	 *@throws IllegalArgumentException
	 *       if input objects are invalid
	 *
	 */
	public void configurePCMPlayerWeight(AudioDevice audioDevObj, PcmPlayerConfig pcmPlayerConfigObj)
						throws IllegalArgumentException
	{
//[FEATURE_KARAOKE_START]//
		if((audioDevObj == null) || (pcmPlayerConfigObj == null))
		{
			throw new IllegalArgumentException("input object null");
		}
		else
		{
			final int deviceId = audioDevObj.getHandle();
			final int pcmplayerWeight = pcmPlayerConfigObj.getPcmPlayerWeight();
			natconfigurePCMPlayerWeight(deviceId, pcmplayerWeight);
		}
//[FEATURE_KARAOKE_END]//
	}

	/**
	 * Method to start mixing the audio from the PCM player with the
	 * the audio from audio decoder
	 *
	 * @param audioDevObj
	 *		{@link com.nds.core.pluggable.device.audiodevice.AudioDevice} object recieved with the
	 *      	{@link com.nds.core.pluggable.device.DeviceConnectionListener} notification
	 *
	 * @throws KaraokeActionFailedException
	 *      if enabling audio mixing fails
	 *
	 * @throws IllegalArgumentException
	 *       if input audioDevObj is invalid
	 */
	public void startAudioMixing(AudioDevice audioDevObj)
						throws KaraokeActionFailedException, IllegalArgumentException
	{
//[FEATURE_KARAOKE_START]//
		if(audioDevObj == null)
		{
			throw new IllegalArgumentException("input object null");
		}
		else
		{
			final int deviceId = audioDevObj.getHandle();
			if(natplayAudioAndMix(deviceId) != true)
			{
				throw new KaraokeActionFailedException();
			}
		}
//[FEATURE_KARAOKE_END]//
	}


	/**
	 * Method to stop mixing the audio from the PCM player with the
	 * the audio from audio decoder
	 *
	 * @param audioDevObj
	 *		{@link com.nds.core.pluggable.device.audiodevice.AudioDevice} object recieved with the
	 *      	{@link com.nds.core.pluggable.device.DeviceConnectionListener} notification
	 *
	 * @throws KaraokeActionFailedException
	 *      if disabling audio mixing fails
	 *
	 * @throws IllegalArgumentException
	 *       if input audioDevObj is invalid
	 */
	public void stopAudioMixing(AudioDevice audioDevObj)
						throws KaraokeActionFailedException, IllegalArgumentException
	{
//[FEATURE_KARAOKE_START]//
		if(audioDevObj == null)
		{
			throw new IllegalArgumentException("input object null");
		}
		else
		{
			final int deviceId = audioDevObj.getHandle();
			if(natstopAudioAndMix(deviceId) != true)
			{
				throw new KaraokeActionFailedException();
			}
		}
//[FEATURE_KARAOKE_END]//
	}


	/**
	 * Method to set a default PCM player weight when no audio device is connected so as to maintain
	 * the audio level at the mixer output same as when a device is plugged in.
	 *
	 * @param pcmPlayerConfigObj
	 * 		{@link com.nds.core.karaokeManager.PcmPlayerConfig} object with
	 *            the default weight of the pcm player output. Depending on this value, the audio decoder output value will
	 *            be set
	 *@throws IllegalArgumentException
	 *       if input object is invalid/null
	 *
	 */
	public void configureDefaultPCMPlayerWeight(final PcmPlayerConfig pcmPlayerConfigObj)
						throws IllegalArgumentException
	{
//[FEATURE_KARAOKE_START]//
		if(pcmPlayerConfigObj == null)
		{
			throw new IllegalArgumentException("input object null");
		}
		else
		{
			final int deviceId = -1;
			final int pcmplayerWeight = pcmPlayerConfigObj.getPcmPlayerWeight();
			natconfigurePCMPlayerWeight(deviceId, pcmplayerWeight);
		}
//[FEATURE_KARAOKE_END]//
	}


	/**
	 * **************** Native functions ****************
	 */
//[FEATURE_KARAOKE_START]//
	/**
	 * Sets the weights for audio decoder and pcm player
	 */
	private static native boolean natconfigurePCMPlayerWeight(
			int deviceId, int pcmPlayerWeight);

	/**
	 * Starts the mixing of audio decoder and pcm player
	 */
	private static native boolean natplayAudioAndMix(int deviceId);

	/**
	 * stops the mixing of audio decoder and pcm player
	 */
	private static native boolean natstopAudioAndMix(int deviceId);
//[FEATURE_KARAOKE_END]//

}
