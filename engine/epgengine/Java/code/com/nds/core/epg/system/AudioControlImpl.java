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
 *  File Name           :  AudioControlImpl.java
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

package com.nds.core.epg.system;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.AudioControl;
import com.nds.epg.system.DolbyDigitalException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/**
 * <code>AudioControlImpl</code> is the implementation of the abstract class
 * <code>AudioControl</code>
 * 
 */
public final class AudioControlImpl implements AudioControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_MUTE_ENABLED_MASK = 0x0001;

	private static final int COMMIT_VOLUME_MASK = 0x0002;

	private static final int COMMIT_DEFAULT_DELAY_MASK = 0x0004;

	private static final int COMMIT_DEFAULT_VOLUME_MASK = 0x0008;

	private static final int COMMIT_PREF_AUDIO_LANG_MASK = 0x0010;

	private static final int COMMIT_AUDIO_ROUTING_MASK = 0x0020;

	private static final int COMMIT_INPUT_AUDIO_PREFERENCE_MASK = 0x0040;

	// Data Members

	/**
	 * String that represents the preferred audio language
	 */
	private String[] prefAudioLang;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * Mute Disabled/Enabled
	 */
	private int muteEnabled;

	/**
	 * volume level
	 */
	private int volume;

	/**
	 * Default AUDIO DELAY
	 */
	private int defaultDelay;

	/**
	 * Default volume level
	 */
	private int defaultVolume;

	/**
	 * Audio Routing
	 */
	private int audioRouting;

	/**
	 * Audio Device Type
	 */
	private int audioDeviceType;

	/**
	* Input Audio preference(language/type)
	*/
	private int inputAudioPreference;
	
	/**
	 * Constructs an <code>AudioControlImpl</code> object
	 */
	public AudioControlImpl() {
		/* Initialise attributes to default values */
		commitMask = COMMIT_NONE_MASK;
		muteEnabled = JNI.ERROR;
		volume = JNI.ERROR;
		defaultDelay = JNI.ERROR;
		defaultVolume = JNI.ERROR;
		prefAudioLang = new String[AUDIO_MAX_LANG_PREF];
		audioDeviceType = (int) AudioControl.AUDIODEVICE_SPDIF;
		audioRouting = (int) AudioControl.AUDIO_ROUTING_NORMAL;
		inputAudioPreference = (int) AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE;
	}

	/**
	 * Constructs an <code>AudioControlImpl</code> object
	 */
	public AudioControlImpl(final byte audioDeviceType) {
		/* Initialise attributes to default values */
		commitMask = COMMIT_NONE_MASK;
		muteEnabled = JNI.ERROR;
		volume = JNI.ERROR;
		defaultDelay = JNI.ERROR;
		defaultVolume = JNI.ERROR;
		prefAudioLang = new String[AUDIO_MAX_LANG_PREF];
		this.audioDeviceType = (int) audioDeviceType;
		audioRouting = (int) AudioControl.AUDIO_ROUTING_NORMAL;
		inputAudioPreference = (int) AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE;
	}

	/**
	 * Get the currently selected preferred audio language at the passed
	 * preference 'types' Core supports a maximum of 3 audio preference
	 * languages. This determines the order they are selected in. Select using
	 * PREF1_LANG, PREF2_LANG or PREF3_LANG
	 * 
	 * @return The ISO639 for the language at the passed 'type'
	 * @throws InvalidParameterException
	 */
	public String getPreferredAudioLanguage(final int prefType)
			throws InvalidParameterException {

		if (prefType < AudioControl.AUDIO_PREF1_LANG
				|| prefType > AudioControl.AUDIO_PREF3_LANG) {
			throw new InvalidParameterException(0, "Invalid preference index");
		}

		return prefAudioLang[prefType];
	}

	/**
	 * Returns the preferred audio language at the passed 'type' Core supports a
	 * maximum of 3 audio preference languages. This determines the order they
	 * are selected in. Select using PREF1_LANG, PREF2_LANG or PREF3_LANG - e.g.
	 * id set English as favourite (prefType = PREF1_LANG), Spanish as next
	 * (preType = PREF2_LANG) and Chinese as 3rd favourite (prefType =
	 * PREF3_LANG), then getPreferredAudioLanguage( 1 ); would return "spa"
	 * 
	 * @param prefType
	 *            The 'type' of preference to set - first, second or third
	 *            choice
	 * @param isoLang
	 *            The language for the passed type
	 * @return 0 if set preferred language OK -1 if failed to set language
	 * @throws UnableToSetParameterExceptio
	 *             InvalidParameterException
	 */
	public void setPreferredAudioLanguage(final int prefType,
			final String isoLang) throws InvalidParameterException {

		if (prefType < AudioControl.AUDIO_PREF1_LANG
				|| prefType > AudioControl.AUDIO_PREF3_LANG) {
			throw new InvalidParameterException(0, "Invalid preference index");
		}

		if (isoLang == null
				|| isoLang.length() != AudioControl.AUDIO_LANG_CODE_STR_LEN) {
			throw new InvalidParameterException(0, "Invalid language ISO code");
		}

		prefAudioLang[prefType] = isoLang;
		commitMask |= COMMIT_PREF_AUDIO_LANG_MASK;
	}

	/**
	 * Get the current audio output level from RAM.
	 */
	public int getAudioOutputLevel() {
		return volume;
	}

	/**
	 * Set the audio output level in RAM.
	 */
	public void setAudioOutputLevel(final int level)
			throws InvalidParameterException {
		if ((level < 0) || (level > 100))
			throw new InvalidParameterException(0, "Invalid audio level");

		this.volume = level;
		commitMask |= COMMIT_VOLUME_MASK;
	}

	/**
	 * Get the default audio output level from Core NVRAM.
	 */
	public int getDefaultAudioOutputLevel() {
		return defaultVolume;
	}

	/**
	 *
	 */
	public byte getAudioDeviceType() {
		return (byte) this.audioDeviceType;
	}

	/**
	 * Set the default audio output level in Core NVRAM.
	 */
	public void setDefaultAudioOutputLevel(final int level)
			throws InvalidParameterException {
		if ((level < 0) || (level > 100))
			throw new InvalidParameterException(0, "Invalid audio level");

		this.defaultVolume = level;
		this.volume = level;
		commitMask |= COMMIT_DEFAULT_VOLUME_MASK;
	}

	/**
	 * Set the default audio output level in Core NVRAM.
	 * @param setBothVolumeLevel
	 * 			if true, set both defaultVolume and volume. if false, set only defaultVolume
	 */
	public void setDefaultAudioOutputLevel(final int level,
			final boolean setBothVolumeLevel) throws IllegalArgumentException {
		if ((level < 0) || (level > 100))
			throw new IllegalArgumentException();

		if (setBothVolumeLevel) {
			this.defaultVolume = level;
			this.volume = level;
		} else {
			this.defaultVolume = level;

		}
		commitMask |= COMMIT_DEFAULT_VOLUME_MASK;
	}
	
	/**
	 * Is mute currently enabled
	 * 
	 * @deprecated please use new method {@link #isMuteEnabled(byte)}
	 * @return <CODE>true</CODE> if audio mute is enabled
	 */
	public boolean isMuteEnabled() {
		return (muteEnabled > 0) ? true : false;
	}

	/*** ***************************************************************** ***/

	public boolean isDolbyDigitalDecoderPresent() {
		return natIsDolbyDigitalDecoderPresent();
	}

	public int getDolbyDigitalOutputModeSupport() {
		return natGetDolbyDigitalOperationalModeSupport();
	}

	public int getDolbyDigitalAudioPreference() {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getDolbyDigitalAudioPreference();
	}

	public int getDolbyDigitalOutputMode() {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getDolbyDigitalOutputMode();
	}

	public void setDolbyDigitalOutputMode(final int opmode)
			throws DolbyDigitalException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setDolbyDigitalOutputMode(opmode);
	}

	public void setDolbyDigitalAudioPreference(
			final int dolbyDigitalAudioPreference) throws DolbyDigitalException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setDolbyDigitalAudioPreference(dolbyDigitalAudioPreference);
	}

	public int getAudioDeviceSupport() {
		return natGetAudioDeviceSupport((byte) this.audioDeviceType);
	}

	public int getAudioDeviceOutputMode() {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance())
				.getAudioDeviceOutputMode((byte) this.audioDeviceType);
	}

	public void setAudioDeviceOutputMode(final int outputMode)
			throws DolbyDigitalException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setAudioDeviceOutputMode((byte) this.audioDeviceType,
						outputMode);
	}

	/**
	 * Set the audio Delay
	 * 
	 * @param delay
	 *            Audio Delay to set.
	 * 
	 * @return <CODE>true</CODE> if the audio Delay was sucessfull set
	 * @throws UnableToSetParameterException
	 *             InvalidParameterException
	 */
	public void setAudioDelay(final int delay) throws InvalidParameterException {

		this.defaultDelay = delay;
		commitMask |= COMMIT_DEFAULT_DELAY_MASK;
	}

	/**
	 * Get the Current audio Delay
	 * 
	 * @return Current audio Delay.
	 * 
	 */

	public int getAudioDelay() {
		return defaultDelay;
	}

	/**
	 * Set the audio Routing
	 * 
	 * @param routing
	 *            Audio Routing to set.
	 * 
	 */
	public void setAudioRouting(final byte routing) {
		if ((routing < AudioControl.AUDIO_ROUTING_NORMAL)
				|| (routing > AudioControl.AUDIO_ROUTING_RIGHT))
			throw new IllegalArgumentException("Invalid audio routing");
		this.audioRouting = (int) routing;
		commitMask |= COMMIT_AUDIO_ROUTING_MASK;
	}

	/**
	 * Get the current audio routing value
	 * 
	 * @return Current audio routing value.
	 * 
	 */

	public byte getAudioRouting() {
		return (byte) audioRouting;
	}

	public int mute(final byte type, final boolean muteStatus) {
		int retVal = -1;
		switch (type) {
		case MUTE_TYPE_NON_DIGITAL:
			if (muteStatus) {
				muteEnabled = 1;
			} else {
				muteEnabled = 0;
			}
			commitMask |= COMMIT_MUTE_ENABLED_MASK;
			break;
		case MUTE_TYPE_DIGITAL:
			retVal = natSetDigitalMuteStatus(muteStatus);
			break;
		default:

		}
		return retVal;
	}

	public boolean isMuteEnabled(final byte type) {
		boolean retVal = false;
		switch (type) {
		case MUTE_TYPE_NON_DIGITAL:
			retVal = (muteEnabled > 0) ? true : false;
			break;
		case MUTE_TYPE_DIGITAL:
			retVal = natGetDigitalMuteStatus();
			break;
		default:

		}

		return retVal;
	}

	public int getInputAudioPreference() {
		return inputAudioPreference;
	}

	public void setInputAudioPreference(final int inputAudioPreference)		
			throws InvalidParameterException {
		if ((inputAudioPreference < AudioControl.INPUT_AUDIO_PREFERENCE_BY_LANGUAGE) || 
			(inputAudioPreference > AudioControl.INPUT_AUDIO_PREFERENCE_BY_TYPE))
			throw new InvalidParameterException(0, "Invalid input audio preference");
		
		this.inputAudioPreference = inputAudioPreference;
		commitMask |= COMMIT_INPUT_AUDIO_PREFERENCE_MASK;
	}

	public int getCommitMask() {
		return commitMask;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setAudioControl method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	/**
	 * *************************** Native method decleration
	 * *************************************
	 */

	private static native boolean natIsDolbyDigitalDecoderPresent();

	private static native int natGetAudioDeviceSupport(byte audioDeviceType);

	private static native int natGetDolbyDigitalOperationalModeSupport();

	private static native int natSetDigitalMuteStatus(boolean muteStatus);

	private static native boolean natGetDigitalMuteStatus();

}
