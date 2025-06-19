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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  VideoControl.java                    				*
 *  Author              :  Raghu G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  														*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   satisha  $$Date:   Apr 27 2007 18:16:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.UnableToSetParameterException;

/**
 * The <code>VideoControl</code> provides an interface to perform the settings
 * for the Video Output, such as the Aspect Ratio, the subtitle language and so
 * on.
 */
public interface VideoControl {

	/**
	 * Composite UHF video channel mode - Europe
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_EUR_UHF = 0;

	/**
	 * Composite UHF video channel mode - Chine
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_CHI_UHF = 1;

	/**
	 * Composite UHF video channel mode - USA
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_USA_UHF = 2;

	/**
	 * Composite UHF video channel mode - Japan
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_JAP_UHF = 3;

	/**
	 * Composite UHF video channel mode - Australia
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_AUS_UHF = 4;

	/**
	 * Composite VHF video channel mode - Japan
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_JAP_VHF = 5;

	/**
	 * Composite VHF video channel mode - USA
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_USA_VHF = 6;

	/**
	 * Composite VHF video channel mode - WEU
	 */
	public static final int VIDEO_OUTPUT_CHANNEL_MODE_WEU_VHF = 7;

	/**
	 * Auto tune option for booked program; the user needs to be reminded of the
	 * booking
	 */
	public static final int AUTO_TUNE_OPTION_REMIND = 0;

	/**
	 * Auto tune option for booked program; Tune to the booked program
	 */
	public static final int AUTO_TUNE_OPTION_AUTO_TUNE = 1;

	/**
	 * Auto tune option for booked program; wake up
	 */
	public static final int AUTO_TUNE_OPTION_WAKEUP = 2;

	/**
	 * Language preference 'levels' as defined by Core API. Override language
	 * preference level
	 */
	public static final int VIDEO_OVERRIDE_LANG = 0;

	/**
	 * Language preference 'levels' as defined by Core API. Preference level 1.
	 */
	public static final int VIDEO_PREF1_LANG = 1;

	/**
	 * Language preference 'levels' as defined by Core API. Preference level 2.
	 */
	public static final int VIDEO_PREF2_LANG = 2;

	/**
	 * Language preference 'levels' as defined by Core API. Preference level 3.
	 */
	public static final int VIDEO_PREF3_LANG = 3;

	/**
	 * Language preference 'levels' as defined by Core API. Default Language.
	 */
	public static final int VIDEO_DEFAULT_LANG = 4;

	/**
	 * Length of the ISO639 Language code
	 */
	public static final int VIDEO_LANG_CODE_STR_LEN = 3;

	/**
	 * Max number of language preferences allowed
	 */
	public static final int VIDEO_MAX_LANG_PREF = 3;

	/**
	 *  This Constant when used TVType SD need to be stored in NVRAM
	 */
	public static final int TV_TYPE_SD = 0;

	/**
	 *  This Constant when used  TVType HD need to be stored in NVRAM
	 */
	public static final int TV_TYPE_HD = 1;

    /** Port bit masks for DVI port */
	public static final int DVI_PORT_MASK = 0x01;

	/** Port bit masks for HDMI port */
	public static final int HDMI_PORT_MASK = 0x02;

	/** Port bit masks for RGBHV port */
	public static final int RGBHV_PORT_MASK = 0x04;

	/** Port bit masks for YPrPb port */
	public static final int YPRPB_PORT_MASK = 0x08;

	/** Port bit masks for SD port */
	public static final int SD_PORT_MASK = 0x10;

	/**
	 * Get the current status of the flag which says whether urgent emails
	 * should be displayed
	 *
	 * @return true if to display urgent emails false if not to display urgent
	 *         emails
	 */
	public boolean getShowUrgentEmailOnVideo();

	/**
	 * Change the state of the flag which determines whether urgent emails are
	 * shown.Stores only in local cache. Manager needs to call setVideoControl
	 * to save the changes to NVRAM
	 *
	 * @param bEnable
	 * @throws InvalidParameterException
	 *             bEnable should be true or false.
	 */
	public void setShowUrgentEmailOnVideo(boolean bEnable)
			throws InvalidParameterException;

	/**
	 * Get default subtitle at the passed preference 'preference level' Core
	 * supports a maximum of 3 audio preference languages. This determines the
	 * order they are selected in. Select using PREF1_LANG, PREF2_LANG or
	 * PREF3_LANG
	 *
	 * @return subtitle (String) depending on langauge preference level
	 * @throws InvalidParameterException
	 *             Invalid Preference Index
	 */
	public String getSubtitleLanguage(int preference)
			throws InvalidParameterException;

	/**
	 * Set the default subtitle at the passed preference 'preference level' Core
	 * supports a maximum of 3 audio preference languages. This determines the
	 * order they are selected in. Select using PREF1_LANG, PREF2_LANG or
	 * PREF3_LANG. Stores only in local cache. Manager needs to call
	 * setVideoControl to save the changes to NVRAM
	 *
	 * @param preference
	 *            Preference PREF1_LANG, PREF2_LANG or PREF3_LANG
	 * @param lang
	 *            the ISO639 code of the language
	 * @throws InvalidParameterException
	 *             Invalid language ISO code Invalid Preference Index
	 */
	public void setSubtitleLanguage(int preference, String lang)
			throws InvalidParameterException;

	/**
	 * Get if subtitle is required for same language audio
	 *
	 * @return if subtitle is required for same language audio (boolean)
	 */
	public boolean isSubtitleOnSameAudioInput();

	/**
	 * Set if subtitle is required for same language audio.Stores only in local
	 * cache. Manager needs to call setVideoControl to save the changes to NVRAM
	 *
	 * @param bEnable
	 *            flag that determines if the option is required enable/disable
	 */
	public void setSubtitleOnSameAudioInput(boolean bEnable);

	/**
	 * Get if automaticaly tune booked program is enable/disable
	 *
	 * @return if automaticaly tune booked program is enable/disable (boolean)
	 */
	public int getAutoTuneOption();

	/**
	 * Set if automaticaly tune booked program is enable/disable. Stores only in
	 * local cache. Manager needs to call setVideoControl to save the changes to
	 * NVRAM.
	 *
	 * @param autoTuneOption
	 *            One of the Auto tune options,
	 * @see com.nds.epg.system.VideoControl
	 * @throws InvalidParameterException
	 *             Auto tune option must be between (0-2)
	 */
	public void setAutoTuneOption(int autoTuneOption)
			throws InvalidParameterException;

	/**
	 * Gets Video-Output channel settings
	 *
	 * @return composite video output channel number
	 */
	public int getCompositeVideoOutputChannelNumber();

	/**
	 * Gets Video-Output channel Mode
	 *
	 * @return composite video output channel mode
	 */
	public int getCompositeVideoOutputChannelMode();

	/**
	 * Determine whether setting the composite video ouput is supported or not.
	 *
	 * @return true if supported. false otherwise.
	 */
	public boolean isCompositeVideoOutputSupported();

	/**
	 * Sets Video-Output channel Number. Stores only in local cache. Manager
	 * needs to call setVideoControl to save the changes to NVRAM
	 *
	 * @param compositeVideoChannelNumber
	 *            channel number to set the composite video output for
	 * @throws InvalidParameterException
	 *             hannel Number should be between 0-255
	 */
	public void setCompositeVideoChannelNumber(int compositeVideoChannelNumber)
			throws InvalidParameterException;

	/**
	 * Sets Video-Output channel settings Mode. Stores only in local cache.
	 * Manager needs to call setVideoControl to save the changes to NVRAM
	 *
	 * @param compositeVideoChannelMode
	 *            one of the UHF/VHF channel modes mentioned in
	 *            com.nds.epg.system.VideoControl
	 * @throws InvalidParameterException
	 *             Invalid channel output mode
	 */
	public void setCompositeVideoChannelMode(int compositeVideoChannelMode)
			throws InvalidParameterException;

	/**
	 * Enable the video plane.
	 *
	 */
	public void enableVideoPlane();

	/**
	 * Disable (switch off) the video plane.
	 *
	 */
	public void disableVideoPlane();

	/**
	 * Return the current activation state of the video plane.
	 *
	 * @return <code>true</code> if plane is enabled , <code>false</code>
	 *         otherwise.
	 */
	public boolean isVideoPlaneEnabled();

	/**
	 * Set the size and position of the Video output Window.
	 *
	 * @param rectangle
	 *            output rectangle.
	 * @throws UnabletoSetParameterException
	 *             if output window was not set
	 * @throws InvalidParameterException
	 *             If null object passed
	 */
	public void setVideoOutputWindow(Rectangle rectangle)
			throws UnableToSetParameterException, InvalidParameterException;

	/**
	 * Set the size and position of the Video output Window.Stores only in local
	 * cache. Manager needs to call setVideoControl to save the changes to NVRAM
	 *
	 * @param p
	 *            Top-left corner of output window.
	 * @param d
	 *            Size of output window.
	 * @throws UnableToSetParameterException
	 *             if the window output could not be set.
	 */
	public void setVideoOutputWindow(Point p, Dimension d)
			throws UnableToSetParameterException, InvalidParameterException;

	/**
	 * Set the size and position of the Video output Window, and move there in
	 * steps: if the output video window is enabled, move the window linearly
	 * from the current position towards the specified position and size in the
	 * specified number of steps and apply scaling as appropriate. If the output
	 * video window is disabled, just set the output window coordinates and
	 * size. Stores only in local cache. Manager needs to call setVideoControl
	 * to save the changes to NVRAM If width and height are 0, the window will
	 * be full-screen.
	 *
	 * @param r
	 *            output rectangle.
	 * @param steps
	 *            number of steps taken to move the window
	 * @throws UnableToSetParameterException
	 *             if the window output could not be set.
	 */
	public void moveVideoOutputWindow(Rectangle r, int steps)
			throws UnableToSetParameterException, InvalidParameterException;

	/**
	 * Set the size and position of the Video output Window, and move there in
	 * steps: if the output video window is enabled, move the window linearly
	 * from the current position towards the specified position and size in the
	 * specified number of steps and apply scaling as appropriate. If the output
	 * video window is disabled, just set the output window coordinates and
	 * size. Stores only in local cache. Manager needs to call setVideoControl
	 * to save the changes to NVRAM If width and height are 0, the window will
	 * be full-screen.
	 *
	 * @param p
	 *            Top-left corner of output window.
	 * @param d
	 *            Size of output window.
	 * @param steps
	 *            number of steps taken to move the window
	 * @throws UnableToSetParameterException
	 *             if the window output could not be set
	 */
	public void moveVideoOutputWindow(Point p, Dimension d, int steps)
			throws UnableToSetParameterException, InvalidParameterException;

	/**
	 * Set the video input window to use all available video data. Stores only
	 * in local cache. Manager needs to call setVideoControl to save the changes
	 * to NVRAM
	 *
	 * @throws UnableToSetParameterException
	 *             if the video input window was failed to set
	 */
	public void setVideoInputFullSource() throws UnableToSetParameterException;

	/**
	 * Get the Video Standard.
	 */
	public int getVideoStandardType();

	/**
	 * Application can set the value of Video Standard according to Line
	 * Standards.These are the line standards and corrosponding values of video
	 * standards. 1)625 Line Standard 2)525 Line Standard PAL_BG NTSC_M PAL_I
	 * PAL_M PAL_N SECAM_M SECAM PAL_525 NTSC_625 PAL_DK PAL_H SECAM_BG SECAM_DK
	 *
	 * @param videoStandardType
	 *            Video Standards which you want to set according to Line
	 *            Standards See the VideoStandardType Values
	 * @throws InvalidParameterException
	 *             if the VideoStandards is not correct according to line
	 *             standards.
	 */
	public void setVideoStandardType(int videoStandardType)
			throws InvalidParameterException;

	/**
	 * @deprecated Use VideoOutputGroup.setTransientAspectRatioDisplayFormat()
	 * and VideoOutputGroup.applyTransientAspectRatioDisplayFormat<br>
	 * Set the Display Format setting, only for the current channel. <br>
	 * Application can set the Dispaly format According to Aspect Ratio. Display
	 * Format settings will be reset with NVARM value on channel change.
	 *
	 * @param transientDisplayFormat
	 *            The display mode to be chosen for display when there is a
	 *            mismatch in the aspect ratios.
	 * @throws InvalidParameterException
	 *             invalid Display format
	 */
	public void setTransientDisplayFormat(int transientDisplayFormat)
			throws InvalidParameterException, UnableToSetParameterException;

	/**
	 * @deprecated Use VideoOutputGroup.getCurrentDisplayFormat()<br>
	 * Get the Transient display format value for SD <br>
	 *
	 * @see com.nds.epg.system.DisplayModeType Display Mode
	 *
	 * @return the Transient display Format.
	 * @throws ControlException
	 *             If the get operation failed
	 */
	public int getTransientDisplayFormat() throws ControlException;

	/**
	 * Get a list of available Video Output Groups<br>
     *
	 * @return An array of VideoOutputGroup.
	 * @throws ControlException
	 *
	 */
	public VideoOutputGroup[] getVideoOutputGroups() throws ControlException;

	/**
	* Set the current TVType setting in NVRAM. Manager
	* needs to call setTVType  to save the changes to NVRAM
	*
	* @param tvtype
	*            TV_TYPE_SD or TV_TYPE_HD
	*
	* @throws IllegalArgumentException
	*             invalid tvtype
	*/
	public void  setTVType(int tvtype) throws IllegalArgumentException;

	/**
	* Get the current tvtype Stored in NVRAM.
	*
	* @return The TVType SD/HD
	*/

	public int getTVType();

	/**
	 * Application can make use of this method to enable required output ports.
	 * This method takes port bit mask as input. Application need to set required port bit masks.
	 * In addition to enabling the ports passed as bit mask, this method will disable all remaining
	 * available ports.
	 *
	 * If requested port is already enabled/active. then there will no change in the port state.
	 *
	 * @param portMasks
	 *            - Bit masks of all AV ports that has to be enabled Example:
	 *            portMask = {@link #DVI_PORT_MASK} | {@link #SD_PORT_MASK} this
	 *            Will enable DVI and SD port and disables all remaining ports.
	 *            Available bit masks are {@link #DVI_PORT_MASK},
	 *            {@link #HDMI_PORT_MASK}, {@link #RGBHV_PORT_MASK},
	 *            {@link #YPRPB_PORT_MASK}, {@link #SD_PORT_MASK}.
	 *            Application can get available Port list via {@link #getVideoOutputGroups()}
	 *
	 * @return void
	 *
	 * @throws ControlException
	 *             - in case set operation failed.
	 *         IllegalArgumentException
	 *         	   - in case wrong port bit mask is passed.
	 *         FeatureNotSupportedException
	 *             - in case HDSUPPORT feature is not enabled.
	 */

	public void setActiveOutputPorts(int portMasks) throws ControlException;

	/**
	 * Application can use this method to get currently active ports. If the list doesn't
	 * contain any available ports, that means those ports are disabled.
	 * <p>
	 * Active output ports will be persisted in NVRAM when {@link #setActiveOutputPorts(int)}
	 * was called.
	 * </p>
	 *
	 * @return int - Bit mask of active video output ports.
	 *          Available bit masks are {@link #DVI_PORT_MASK},
	 *         {@link #HDMI_PORT_MASK}, {@link #RGBHV_PORT_MASK},
	 *         {@link #YPRPB_PORT_MASK}, {@link #SD_PORT_MASK}
	 *
	 * @throws ControlException
	 *             - in case get operation failed.
	 *         FeatureNotSupportedException
	 *             - in case HDSUPPORT feature is not enabled.
	 */
	public int getActiveOutputPorts() throws ControlException;
}
