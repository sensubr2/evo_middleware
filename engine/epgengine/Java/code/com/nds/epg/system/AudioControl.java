/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  AudioControl.java
 *  Author              :  raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * The <code>AudioControl</code> provides an interface for controlling the
 * audio related settings. E.g Audio preference language, default sound volume
 * level.
 * 
 */
public interface AudioControl {

	/**
	 * Language preference 'levels' as defined by Core API. Preference level 1.
	 */
	public static final int AUDIO_PREF1_LANG = 0;

	/**
	 * Language preference 'levels' as defined by Core API. Preference level 2.
	 */
	public static final int AUDIO_PREF2_LANG = 1;

	/**
	 * Language preference 'levels' as defined by Core API. Preference level 3.
	 */
	public static final int AUDIO_PREF3_LANG = 2;

	/**
	 * Language preference 'levels' as defined by Core API. Override language
	 * pref level
	 */
	public static final int AUDIO_OVERRIDE_LANG = 3;

	/**
	 * Language preference 'levels' as defined by Core API. Default Language.
	 */
	public static final int AUDIO_DEFAULT_LANG = 4;

	/**
	 * String length of the ISO639 language code
	 */
	public static final int AUDIO_LANG_CODE_STR_LEN = 3;

	/**
	 * Max number of language preferences allowed
	 */
	public static final int AUDIO_MAX_LANG_PREF = 3;

	/**
	 * To mute the non-digital output.
	 */
	public static final byte MUTE_TYPE_NON_DIGITAL = 0;

	/**
	 * To mute the digital output.
	 */
	public static final byte MUTE_TYPE_DIGITAL = 1;

	/**
     * Audio Device interface type S/PDIF.
     */
    public static final byte AUDIODEVICE_SPDIF = 0;


    /**
     * Audio Device interface type HDMI.
     */
    public static final byte AUDIODEVICE_HDMI = 1;

	/**
	 * Default box audio routing. 
	 */
	public static final byte AUDIO_ROUTING_NORMAL = 0;

	/**
	 * Audio shall be available for audio mono of the box. 
	 */
	public static final byte AUDIO_ROUTING_MONO = 1;
	
	/**
	 * Audio shall be available at audio L output of the box. 
	 */
	public static final byte AUDIO_ROUTING_LEFT = 2;
	
	/**
	 * Audio shall be available at audio R output of the box. 
	 */
	public static final byte AUDIO_ROUTING_RIGHT = 3;

	/**
	 * input audio preference by audio language
	 */
	public static final byte INPUT_AUDIO_PREFERENCE_BY_LANGUAGE = 0;

	/**
	 * input audio preference by audio type
	 */
	public static final byte INPUT_AUDIO_PREFERENCE_BY_TYPE = 1;
	
	/**
	 * Get the currently selected preferred audio language at the passed
	 * preference 'preference level' Core supports a maximum of 3 audio
	 * preference languages. This determines the order they are selected in.
	 * Select using PREF1_LANG, PREF2_LANG or PREF3_LANG - e.g. if set English
	 * as favourite (prefType = 0), Spanish as next (preType = 1) and Chinese as
	 * 3rd favourite (prefType = 2), then getPreferredAudioLanguage( 1 ); would
	 * return "spa"
	 * 
	 * @param prefType
	 *            The 'type' of preference to set - first, second or third
	 *            choice
	 * @return The ISO639 for the language at the passed 'type'
	 * @throws InvalidParameterException
	 *             In case of Invalid Preference type
	 */
	public String getPreferredAudioLanguage(int prefType)
			throws InvalidParameterException;

	/**
	 * Returns the preferred audio language at the passed 'preference level'
	 * Core supports a maximum of 3 audio preference languages. This determines
	 * the order they are selected in. Select using PREF1_LANG, PREF2_LANG or
	 * PREF3_LANG so if you called: setPreferredAudioLanguage( PREF1_LANG, 'eng' );
	 * setPreferredAudioLanguage( PREF2_LANG, 'spa' );
	 * setPreferredAudioLanguage( PREF3_LANG, 'fra' ); then when decoding, the
	 * IRD would look for an English audio track first. If it found it, it would
	 * play that track If it found no english track, it would look for the
	 * Spanish track. Again, if it found it, it would play it If it found no
	 * spanish track, it would look for a French one If it failed to find any of
	 * the preferences, I believe it will play the track at audio position 0
	 * (default) Stores only in local cache. Manager needs to call
	 * setAudioControl to save the changes to NVRAM
	 * 
	 * @param prefType
	 *            The 'type' of preference to set - first, second or third
	 *            choice
	 * @param isoLang
	 *            The language for the passed type
	 * @throws InvalidParameterException
	 *             In case of Invalid Preference type In case of Invalid
	 *             language ISO code
	 */
	public void setPreferredAudioLanguage(int prefType, String isoLang)
			throws InvalidParameterException;

	/**
	 * Get the current audio output level from RAM
	 * 
	 * @return Current output level. This is given as a percentage of the
	 *         maximum output level (0 - 100).
	 */
	public int getAudioOutputLevel();

	/**
	 * Set the audio output level. Stores only in local cache. Manager needs to
	 * call setAudioControl to save the changes to RAM.
	 * 
	 * @param level
	 *            Output level to set. This is specified as a percentage of the
	 *            maximum output level (0 - 100).
	 * 
	 * @throws InvalidParameterException
	 *             In case of Invalid Audio Level
	 */
	public void setAudioOutputLevel(int level) throws InvalidParameterException;

	/**
	 * Get the default audio output level from Core NVRAM.
	 * 
	 * Note: This method has a overhead of NVRAM read. so it should not be
	 * called frequently.
	 * 
	 * @return default output level. This is given as a percentage of the
	 *         maximum output level (0 - 100).
	 */
	public int getDefaultAudioOutputLevel();

	/**
	 * Set the default audio output level. Stores only in local cache. Manager
	 * needs to call setAudioControl to save the changes to NVRAM.
	 * 
	 * Note: This method has a overhead of NVRAM write. so it should not be
	 * called frequently.
	 * 
	 * @param level
	 *            Output level to set. This is specified as a percentage of the
	 *            maximum output level (0 - 100).
	 * 
	 * @throws InvalidParameterException
	 *             In case of Invalid Audio Level
	 */
	public void setDefaultAudioOutputLevel(int level)
			throws InvalidParameterException;

	/**
	 * Set the default audio output level. Stores only in local cache. Manager
	 * needs to call setAudioControl to save the changes to NVRAM.
	 * 
	 * Note: This method has a overhead of NVRAM write. so it should not be
	 * called frequently.
	 * 
	 * @param level
	 *            Output level to set. This is specified as a percentage of the
	 *            maximum output level (0 - 100).
	 * @param setBothVolumeLevel
	 * 			set both defaultVolume and volume. if false, set only defaultVolume
	 * 
	 * @throws IllegalArgumentException
	 *             In case of Invalid Audio Level
	 */
	public void setDefaultAudioOutputLevel(int level, boolean setBothVolumeLevel)
	throws IllegalArgumentException;
	
	/**
	 * Is mute currently enabled
	 * 
	 * @deprecated please use new method {@link #isMuteEnabled(byte)}
	 * @return <CODE>true</CODE> if audio mute is enabled false otherwise
	 */
	public boolean isMuteEnabled();

	public byte getAudioDeviceType();
	
	/**
	 * If a Dolby Digital decoder is present this API will return true. false
	 * otherwise
	 * 
	 * @return true/false
	 */
	public boolean isDolbyDigitalDecoderPresent();

	/**	 
	 * 
	 * If an Audio Device (S/PDIF or HDMI) interface is present or not, whether Audio Device
	 * supports both decoded and undecoded output, can be obtain by this API.
	 * 
	 * @return --- Audio device support. 
	 * 		   The Audio device support can be as follows:-
	 *         <p>
	 *         1. AUDIODEVICE_SUPPORT_NOT_AVAILABLE 
	 *         </P>
	 *         <p>
	 *         2. AUDIODEVICE_SUPPORT_DECODED_PCM_ONLY
	 *         </P>
	 *         <P>
	 *         3. AUDIODEVICE_SUPPORT_BOTH_DECODED_PCM_AND_UNDECODED_AC3
	 *         </P>
	 * @see DolbyDigitalConstant for more information
	 */
	public int getAudioDeviceSupport();
	
	/**
	 * This API returns true to indicates that the hardware is able to change
	 * the various audio parameters related to ‘Line’ or ‘RF’. The operational
	 * mode support can be one of the following:-
	 * 
	 * @return --- Operational mode support The operational mode supports can be
	 *         as follows:-
	 *         <P>
	 *         1. DOLBYDIGITAL_OUTPUT_SUPPORT_NOT_AVAILABLE
	 *         </p>
	 *         <p>
	 *         2. DOLBYDIGITAL_OUTPUT_SUPPORT_BOTH_STEREO_AND_RF
	 *         </p>
	 *         <p>
	 *         3. DOLBYDIGITAL_OUTPUT_SUPPORT_BOTH_STEREO_AND_MONO
	 *         </p>
	 *         <p>
	 *         4. DOLBYDIGITAL_OUTPUT_SUPPORT_BOTH_MONO_AND_RF
	 *         </p>
	 *         <p>
	 *         5. DOLBYDIGITAL_OUTPUT_SUPPORT_ALL
	 *         </P>
	 * @see DolbyDigitalConstant for more information
	 */
	public int getDolbyDigitalOutputModeSupport();

	/**
	 * This API can be used to retrive the current Dolby Digital preference
	 * Status.
	 * 
	 * @return --- preference status The preference status can be one of the
	 *         following:-
	 *         <p>
	 *         1. AUDIO_PREFERENCE_DOLBYDIGITAL,
	 *         </p>
	 *         <p>
	 *         2. AUDIO_PREFERENCE_MPEG,
	 *         </p>
	 *         <p>
	 *         3. AUDIO_PREFERENCE_DOLBYDIGITAL_DISABLE,
	 *         </p>
	 *         <p>
	 *         4. AUDIO_PREFERENCE_DOLBYDIGITAL_ONLY
	 *         </p>
	 * @see DolbyDigitalConstant for more information
	 */
	public int getDolbyDigitalAudioPreference();

	/**
	 * This API can be used to set different audio stream between AC3(Dolby) and
	 * MPEG as an input to the system. Enabling or Disabling of AC3 can be done
	 * througe this API.
	 * 
	 * If the Application makes calls to this API asking to enable AC3 but there
	 * is no Dolby Digital hardware available then DolbyControlException will be
	 * thrown.
	 * 
	 * @param ---
	 *            Dolby Digital Audio Preference The preference can be one of
	 *            the following:-
	 *            <p>
	 *            1. AUDIO_PREFERENCE_DOLBYDIGITAL,
	 *            </p>
	 *            <p>
	 *            2. AUDIO_PREFERENCE_MPEG,
	 *            </p>
	 *            <p>
	 *            3. AUDIO_PREFERENCE_DOLBYDIGITAL_DISABLE,
	 *            </p>
	 *            <p>
	 *            4. AUDIO_PREFERENCE_DOLBYDIGITAL_ONLY
	 *            </p>
	 * @see DolbyDigitalConstant for more information
	 * @throws DolbyDigitalException
	 *             IF UNABLE TO SET AUDIO PREFERENCE
	 */
	public void setDolbyDigitalAudioPreference(int dolbyDigitalAudioPreference)
			throws DolbyDigitalException;

	/**
	 * API to get the current Dolby Digital operational mode
	 * 
	 * @return --- Operational Mode The operational mode can be as follows:-
	 *         <p>
	 *         1. DOLBYDIGITAL_OUTPUT_LINE_MONO,
	 *         </P>
	 *         <P>
	 *         2. DOLBYDIGITAL_OUTPUT_LINE_STEREO,
	 *         </P>
	 *         <P>
	 *         3. DOLBYDIGITAL_OUTPUT_RF
	 *         </P>
	 * @see DolbyDigitalConstant for more information
	 */
	public int getDolbyDigitalOutputMode();

	/**
	 * In this API can be used to configure the Dolby Digital output. Using this
	 * API an audio can be destined to direct ‘line’ output, or destined to be
	 * remodulated for output via RF television frequencies.
	 * DolbyDigitalException will be thrown if unable to set
	 * 
	 * @param opmode---
	 *            Operational Mode The operational mode can be as follows:-
	 *            <p>
	 *            1. DOLBYDIGITAL_OUTPUT_LINE_MONO,
	 *            </P>
	 *            <P>
	 *            2. DOLBYDIGITAL_OUTPUT_LINE_STEREO,
	 *            </P>
	 *            <P>
	 *            3. DOLBYDIGITAL_OUTPUT_RF
	 *            </P>
	 * @see DolbyDigitalConstant for more information
	 * @throws DolbyDigitalException
	 *             IF UNABLE TO SET AUDIO PREFERENCE
	 */
	public void setDolbyDigitalOutputMode(int outputmode)
			throws DolbyDigitalException;
	
	/**
	 * 
	 * This API can be used to select between decoded PCM,raw Dolby Digital and
	 * undecoded Enhanced Dolby Digital data as an output. DolbyDigitalException
	 * will be thrown if unable to set
	 * 
	 * @param outputMode
	 *            <p>
	 *            Dolby Digital Output Mode. Output mode can be as follows:- <br>
	 *            1.
	 *            {@link DolbyDigitalConstant#DOLBYDIGITAL_OUTPUT_DECODED_PCM}
	 *            </p>
	 *            <p>
	 *            2.
	 *            {@link DolbyDigitalConstant#DOLBYDIGITAL_OUTPUT_UNDECODED_AC3}
	 *            </P>
	 *            3.
	 *            {@link DolbyDigitalConstant#DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS}
	 * 
	 * @throws DolbyDigitalException <br>
	 *             If unable to set audio output preference <br>
	 *             {@link DolbyDigitalException#UNABLE_TO_SET_AUDIO_OUTPUT_PREFERENCE}<br>
	 * 
	 *             If audio output preference is set with Audio device type -
	 *             SPDIF <br>
	 *             {@link DolbyDigitalException#INVALID_AUDIO_OUTPUT_PREFERENCE}
	 */
	public void setAudioDeviceOutputMode(int outputMode)
			throws DolbyDigitalException;
	
	/**
	 * 
	 * To get the current Audio device output mode.
	 * 
	 * @return --- Dolby Digital Output Mode. Output mode can be as follows:-
	 *         <p>
	 *         1. {@link DolbyDigitalConstant#DOLBYDIGITAL_OUTPUT_DECODED_PCM}
	 *         </p>
	 *         <p>
	 *         2. {@link DolbyDigitalConstant#DOLBYDIGITAL_OUTPUT_UNDECODED_AC3}
	 *         </P>
	 *         3.
	 *         {@link DolbyDigitalConstant#DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS}
	 * 
	 */
	public int getAudioDeviceOutputMode();

	/**
	 * Set the audio Delay . Stores only in local cache. APPLICATION needs to
	 * call SystemManager.setAudioDelay to save the changes to NVRAM & Core
	 * 
	 * @param level
	 *            Audio Delay to set.
	 * 
	 * @throws InvalidParameterException
	 *             In case of Invalid Audio Delay
	 * 
	 * This SetAudioDelay will give option to user to choose an audio delay.
	 */

	public void setAudioDelay(int delay) throws InvalidParameterException;

	/**
	 * Get the current audio Delay
	 * 
	 * @return Current Audio Delay.
	 */

	public int getAudioDelay();

	/**
	 * Set the audio routing . Stores only in local cache. Manager
	 * needs to call setAudioControl to save the changes to NVRAM.
	 * 
	 * @param routing
	 *            Audio Routing to set.
	 * 
	 * @throws IllegalArgumentException
	 *             In case of Invalid Audio Routing
	 * 
	 */
	public void setAudioRouting(byte routing) throws IllegalArgumentException; 

	/**
	 * Get the current audio routing value.
	 * 
	 * @return current audio routing value.
	 */
	public byte getAudioRouting();
	
	/**
	 * This method will enable or disable the digital mute.
	 * 
	 * @param byte -
	 *            type of Mute (COMPONENT/AC-3)
	 * @param boolean -
	 *            <code>true</code> if digital mute needs to be enabled,
	 *            <code>false</code> otherwise
	 * @return int – returns the status whether the digital mute was set
	 *         successfully ( 0 if OK , -1 otherwise )
	 */
	public int mute(byte type, boolean muteStatus);

	/**
	 * This method returns the current state of the digital mute. The state is
	 * maintained by Core.
	 * 
	 * @param byte -
	 *            type of Mute (COMPONENT/AC-3)
	 * @return boolean - code>true</code> if digital mute is enabled<code>false</code>
	 *         otherwise
	 */
	public boolean isMuteEnabled(byte type);

	/**
	 * This API can be used to get input audio preference, either preference by language 
	 * or by audio type[dolby/PCM]. 
	 * 
	 * @param ---
	 *            Input Audio Preference The preference can be one of
	 *            the following:-
	 *            <p>
	 *            1. INPUT_AUDIO_PREFERENCE_BY_LANGUAGE,
	 *            </p>
	 *            <p>
	 *            2. INPUT_AUDIO_PREFERENCE_BY_TYPE,
	 *            </p>
	 */
	public int getInputAudioPreference();
	

	/**
	 * This API can be used to set input audio preference, either preference by language 
	 * or by audio type[dolby/PCM]. 
	 * 
	 * @param ---
	 *            Input Audio Preference The preference can be one of
	 *            the following:-
	 *            <p>
	 *            1. INPUT_AUDIO_PREFERENCE_BY_LANGUAGE,
	 *            </p>
	 *            <p>
	 *            2. INPUT_AUDIO_PREFERENCE_BY_TYPE,
	 *            </p>
	 * @throws InvalidParameterException
	 *             In case of Invalid input
	 */
	public void setInputAudioPreference(int inputAudioPreference)
			throws InvalidParameterException;

	/** ************************************************************************* */

}
