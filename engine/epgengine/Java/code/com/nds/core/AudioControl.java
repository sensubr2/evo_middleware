/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.AudioControl object implementation
*  File Name           :  AudioControl.java
*  Author              :  Will Gibson
*  Originated          :  Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   amits  $$Date:   Feb 17 2007 17:37:34  $
*
******************************************************************************/

package com.nds.core;

/**
 * <P>Provides the ability to control audio output.</P>
 */
public class AudioControl
{
    /*************************************************************************
    *
    * Native interfaces for setting/getting the value of a particular audio
    * control entity
    *
    * The following audio control IDs and values are supported:
    *
    * Control ID |Description  |Supported Values
    * ----------------------------------------------------------------
    * 0          |Mute         |0 (disabled) or 1 (enabled)
    * 1          |Volume       |0 - 100 (percentage of maximum output)
    *
    **************************************************************************/
    private static native boolean setAudioControlValue(int controlId, int value);
    private static native boolean setAudioControlValue(boolean value,boolean resetOnExit);
    private static native int getAudioControlValue(int controlId);

    /**
     * Enable/disable mute
     *
     * @param   enable  Boolean flag indicating whether the audio mute should
     *                  be enabled
     *
     * @return  <CODE>true</CODE> if the mute was successfully enabled
     *          or disabled
     */
    public static boolean mute(boolean enable)
    {
        return setAudioControlValue(0, enable ? 1 : 0);
    }

    /**
     * Enable/disable mute status and restore mute status back to EPG state on app exit if required. 
     *
     * @param   enable  Boolean flag indicating whether the audio mute should
     *                  be enabled.
     * @param   enable  Boolean resetOnExit restore mute status on application exit if required.
     *
     * @return  <CODE>true</CODE> if the mute was successfully enabled.
     *          or disabled
     */
    public static boolean mute(boolean enable,boolean resetOnExit)
	{
		if(resetOnExit == true)
		{
			return setAudioControlValue(enable ? true : false,resetOnExit);
		}
		else
		{
			return setAudioControlValue(0, enable ? 1 : 0);
		}
	}


    /**
     * Is mute currently enabled
     *
     * @return  <CODE>true</CODE> if audio mute is enabled
     */
    public static boolean isMuteEnabled()
    {
        return (getAudioControlValue(0) == 1) ? true : false;
    }

    /**
     * Set the audio output level
     *
     * @param   level   Output level to set. This is specified as a
     *                  percentage of the maximum output level (0 - 100).
     *
     * @return  <CODE>true</CODE> if the output level was successfull set
     */
    public static boolean setAudioOutputLevel(int level)
    {
        return setAudioControlValue(1, level);
    }

    /**
     * Get the current audio output level
     *
     * @return  Current output level. This is given as a percentage of the
     *          maximum output level (0 - 100).
     */
    public static int getAudioOutputLevel()
	{
        return getAudioControlValue(1);
    }

    /**
     *
     * DESCRIPTION: This allows the NDS Core to control the routing of audio
     * produced by the MPEG decoding process. (See section 13.2.7 of the
     * Reference Manual).
     *
     * NOTES: See Reference manual for details. Route the output of the MPEG
     * audio decoder according to the following rules:
     *
     * If routing_mode is set to AUDIO_ROUTING_NORMAL: 1. Normal routing with
     * digital left to the left output channel and digital right to the right
     * output channel. 2. RF modulated audio should be set to left and right
     * channels combined at equal levels.
     *
     * If routing_mode is set to AUDIO_ROUTING_MONO: 1. Mono routing where
     * digital left and digital right are combined and sent to both left and
     * right output channels. This output should be passed to the audio gain
     * stage as (left + right)/2 on each channel. 2. RF modulated audio should
     * be set to left and right channels combined at equal levels.
     *
     * If routing_mode is set to AUDIO_ROUTING_LEFT: 1. The digital left is
     * routed to both the left and right output channels. 2. RF modulated audio
     * should be set to left only.
     *
     * If routing_mode is set to AUDIO_ROUTING_RIGHT: 1. The digital right is
     * routed to both the left and right output channels. 2. RF modulated audio
     * should be set to right only.
     *
     */
	 /**
	  * Default box audio routing.
	  */
    public static final int AUDIO_ROUTING_NORMAL = 0;

	/**
	  * Audio shall be available for audio mono of the box.
	  */
    public static final int AUDIO_ROUTING_MONO = 1;
	/**
	  * Audio shall be available at audio L output of the box.
	  */
    public static final int AUDIO_ROUTING_LEFT = 2;
	/**
	  * Audio shall be available at audio R output of the box.
	  */
    public static final int AUDIO_ROUTING_RIGHT = 3;

    // ISO639 string length

    private static final int OSD_LANG_CODE_STR_LEN = 3;

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Sets the channel mode value along with the current right and left volume
     * values.
     *
     * @param channelMode
     *            of the audio output.
     * @param leftVolumeLevel
     *            volume level for the left audio out put channel.
     * @param rightVolumeLevel
     *            volume leve for the rigth audioo out put channel.
     * @return status of the setting
     *
     */

    public static int setAudioRouting(int routing)
    {
        int ret = -1;
		if(routing < AUDIO_ROUTING_NORMAL || routing > AUDIO_ROUTING_RIGHT)
		{
			throw new IllegalArgumentException("Invalid routing value.");
		}
        ret = natSetAudioRouting(routing);
        return ret;
    }

    /**
     * Get the current audio active audio channel mode.
     *
     * @return return the current active channel mode.
     */
    public static int getAudioRouting()
	{
        int ret = -1;
        ret = natGetRouting();
        return ret;
    }

	/**
     * Override the default audio language. Must be called after tuning to a new service. The override effect is not persistent across channel zap.
     *
     *@param	lang 	The language to override the default audio.
     *				Should be ISO639 language string
     * @return  	<CODE>true</CODE> if override default audio is successful
     */

    public static boolean overrideDefaultAudio(String lang)
    {
		int status = -1;

		if ((lang == null) || (lang.length() != OSD_LANG_CODE_STR_LEN))
		{
            throw new IllegalArgumentException("Invalid language ISO code");
		}
		status = natOverrideDefaultAudio(lang);

		return (status == 0) ? true : false;
	}

    private static native int natSetAudioRouting(int channelMode);

    private static native int natGetRouting();
    private static native int natOverrideDefaultAudio(String lang);
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}
