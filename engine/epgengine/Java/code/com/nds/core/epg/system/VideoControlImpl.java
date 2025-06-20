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
 *  File Name           :  VideoOutput.java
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

import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.DisplayModeType;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.VideoStandardType;

public class VideoControlImpl implements VideoControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_SUBTITLE_LANG_MASK = 0x0001;

	/* private static final int COMMIT_TV_ASPECT_RATIO_MASK = 0x0002; -- ULive01715582: No more used --*/

	private static final int COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK = 0x0004;

	private static final int COMMIT_URGENT_MAIL_ENABLE_MASK = 0x0008;

	private static final int COMMIT_SUBTITLE_ON_SAME_INPUT_ENABLE_MASK = 0x0010;

	private static final int COMMIT_VIDEO_STANDARD_TYPE_MASK = 0x0020;

	private static final int COMMIT_COMPOSITE_VIDEO_CHANNEL_MODE_MASK = 0x0080;

	private static final int COMMIT_COMPOSITE_VIDEO_CHANNEL_NUMBER_MASK = 0x0100;

	private static final int COMMIT_TV_TYPE_MASK = 0x200;

	public static final int ALL_PORT_MASK = (VideoControl.YPRPB_PORT_MASK
			| VideoControl.HDMI_PORT_MASK | VideoControl.RGBHV_PORT_MASK
			| VideoControl.YPRPB_PORT_MASK | VideoControl.SD_PORT_MASK);

	/**
	 * Subtitle Language
	 */
	private String[] subtitleLang;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * Auto tune booked prog option
	 */
	private int autoTuneBookedProgram;

	/**
	 * For storing channel-mode of the composite Video Output Settings for the
	 * channel
	 */
	private int compositeVideoChannelMode;

	/**
	 * For storing channel-number on which the composite Video Output Settings
	 * are changed
	 */
	private int compositeVideoChannelNumber;

	/**
	 * Value that determines if subtitle is required for same language audio
	 */
	private int compositeVideoSupported;

	/**
	 * Enable/Disable Urgent mail
	 */
	private int urgentMailEnable;

	/**
	 * Composite video ouput is supported or not
	 */
	private int subtitleOnSameInputEnable;

	/**
	 * For storing and getting Video Standard.
	 */
	private int videoStandardType;

	/**
	 * For storing and getting TV Type.
	 */
	private int tvType;

	/**
	 * The current window state.
	 */
	private static byte videoPlaneEnabled;

	public VideoControlImpl() {
		commitMask = COMMIT_NONE_MASK;
		subtitleOnSameInputEnable = JNI.ERROR;
		urgentMailEnable = JNI.ERROR;
		compositeVideoSupported = JNI.ERROR;
		autoTuneBookedProgram = JNI.ERROR;
		compositeVideoChannelMode = JNI.ERROR;
		compositeVideoChannelNumber = JNI.ERROR;
		subtitleLang = new String[VIDEO_MAX_LANG_PREF];
		videoStandardType = JNI.ERROR;
		tvType = JNI.ERROR;
	}

	/**
	 * Get the current status of the flag which says whether urgent emails
	 * should be displayed
	 * 
	 * @return true if to display urgent emails false if not to display urgent
	 *         emails
	 */
	public boolean getShowUrgentEmailOnVideo() {

		return (urgentMailEnable > 0) ? true : false;
	}

	/**
	 * Change the state of the flag which determines whether urgent emails are
	 * shown
	 * 
	 * @param bEnable
	 * @throws InvalidParameterException
	 */
	public void setShowUrgentEmailOnVideo(final boolean bEnable) {
		if (bEnable) {
			urgentMailEnable = 1;
		} else {
			urgentMailEnable = 0;
		}

		commitMask |= COMMIT_URGENT_MAIL_ENABLE_MASK;
	}

	/**
	 * Get default subtitle at the passed preference 'preference level' Core
	 * supports a maximum of 3 audio preference languages. This determines the
	 * order they are selected in. Select using PREF1_LANG, PREF2_LANG or
	 * PREF3_LANG
	 * 
	 * @return subtitle (String) depending on langauge preference level
	 * @throws InvalidParameterException
	 */
	public String getSubtitleLanguage(final int preference)
			throws InvalidParameterException {

		if (preference < VideoControl.VIDEO_PREF1_LANG
				|| preference > VideoControl.VIDEO_PREF3_LANG) {
			throw new InvalidParameterException(0, "Invalid preference index");
		}

		return subtitleLang[preference - 1];
	}

	/**
	 * Set the default subtitle at the passed preference 'preference level' Core
	 * supports a maximum of 3 audio preference languages. This determines the
	 * order they are selected in. Select using PREF1_LANG, PREF2_LANG or
	 * PREF3_LANG
	 * 
	 * @param preference
	 *            Preference PREF1_LANG, PREF2_LANG or PREF3_LANG
	 * @param lang
	 *            the ISO639 code of the language
	 * @throws InvalidParameterException
	 */

	public void setSubtitleLanguage(final int preference, final String lang)
			throws InvalidParameterException {

		if (preference < VideoControl.VIDEO_PREF1_LANG
				|| preference > VideoControl.VIDEO_PREF3_LANG) {
			throw new InvalidParameterException(0, "Invalid preference index");
		}
		if ((lang == null)
				|| (lang.length() != VideoControl.VIDEO_LANG_CODE_STR_LEN)) {
			throw new InvalidParameterException(0, "Invalid language ISO code");
		}

		subtitleLang[preference - 1] = lang;
		commitMask |= COMMIT_SUBTITLE_LANG_MASK;
	}

	/**
	 * Get if subtitle is required for same language audio
	 * 
	 * @return if subtitle is required for same language audio (boolean)
	 */
	public boolean isSubtitleOnSameAudioInput() {

		return (subtitleOnSameInputEnable > 0) ? true : false;
	}

	/**
	 * Set if subtitle is required for same language audio
	 * 
	 * @param bEnable
	 *            flag that determines if the option is required enable/disable
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 */
	public void setSubtitleOnSameAudioInput(final boolean bEnable) {
		if (bEnable) {
			subtitleOnSameInputEnable = 1;
		} else {
			subtitleOnSameInputEnable = 0;
		}

		commitMask |= COMMIT_SUBTITLE_ON_SAME_INPUT_ENABLE_MASK;
	}

	/**
	 * Get if automaticaly tune booked program is enable/disable
	 * 
	 * @return if automaticaly tune booked program is enable/disable (boolean)
	 */
	public int getAutoTuneOption() {

		return autoTuneBookedProgram;
	}

	/**
	 * Set if automaticaly tune booked program is enable/disable
	 * 
	 * @param autoTuneOption
	 *            One of the Auto tune options,
	 * @see com.nds.epg.system.VideoControl
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 */
	public void setAutoTuneOption(final int autoTuneOption)
			throws InvalidParameterException {
		if (autoTuneOption < AUTO_TUNE_OPTION_REMIND
				|| autoTuneOption > AUTO_TUNE_OPTION_WAKEUP) {
			throw new InvalidParameterException(0,
					"Auto tune option must be between (0-2)");
		}

		autoTuneBookedProgram = autoTuneOption;
		commitMask |= COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK;
	}

	/**
	 * Gets Video-Output channel settings
	 * 
	 * @return ChannelSettings object
	 */
	public int getCompositeVideoOutputChannelNumber() {

		return compositeVideoChannelNumber;
	}

	/**
	 * Gets Video-Output channel Mode
	 * 
	 * @return ChannelSettings object
	 * 
	 */
	public int getCompositeVideoOutputChannelMode() {

		return compositeVideoChannelMode;
	}

	/**
	 * Determine whether setting the composite video ouput is supported or not.
	 * 
	 * @return true if supported. false otherwise.
	 */
	public boolean isCompositeVideoOutputSupported() {

		return (compositeVideoSupported > 0) ? true : false;
	}

	/**
	 * Sets Video-Output channel Number
	 * 
	 * @param compositeVideoChannelNumber
	 *            channel number to set the composite video output for
	 * @throws InvalidParameterException
	 */

	public void setCompositeVideoChannelNumber(
			final int compositeVideoChannelNumber)
			throws InvalidParameterException {
		if ((compositeVideoChannelNumber < 0)
				|| (compositeVideoChannelNumber > 255)) {
			throw new InvalidParameterException(0,
					"Channel Number should be between 0-255");
		}

		this.compositeVideoChannelNumber = compositeVideoChannelNumber;
		commitMask |= COMMIT_COMPOSITE_VIDEO_CHANNEL_NUMBER_MASK;
	}

	/**
	 * Sets Video-Output channel settings Mode
	 * 
	 * @param compositeVideoChannelMode
	 *            one of the UHF/VHF channel modes mentioned in
	 *            com.nds.epg.system.VideoControl
	 * @throws InvalidParameterException
	 */
	public void setCompositeVideoChannelMode(final int compositeVideoChannelMode)
			throws InvalidParameterException {
		if ((compositeVideoChannelMode < VIDEO_OUTPUT_CHANNEL_MODE_EUR_UHF)
				|| (compositeVideoChannelMode > VIDEO_OUTPUT_CHANNEL_MODE_WEU_VHF)) {
			throw new InvalidParameterException(0,
					"Invalid channel output mode");
		}

		this.compositeVideoChannelMode = compositeVideoChannelMode;
		commitMask |= COMMIT_COMPOSITE_VIDEO_CHANNEL_MODE_MASK;
	}

	/**
	 * Enable the video plane.
	 * 
	 * @throws OperationFailedException
	 */
	public void enableVideoPlane() {
		videoPlaneEnabled = 1;
		natChangeVideoState(true);
	}

	/**
	 * Disable (switch off) the video plane.
	 * 
	 * @throws OperationFailedException
	 */
	public void disableVideoPlane() {
		videoPlaneEnabled = 0;
		natChangeVideoState(false);
	}

	/**
	 * Return the current activation state of the video plane.
	 * 
	 * @return <code>true</code> if plane is enabled , <code>false</code>
	 *         otherwise.
	 */
	public boolean isVideoPlaneEnabled() {
		return (videoPlaneEnabled > 0 ? true : false);
	}

	/**
	 * Set the size and position of the Video output Window.
	 * 
	 * @param rectangle
	 *            output rectangle.
	 * @throws UnableToSetParameterException
	 *             if output window was not set
	 */
	public void setVideoOutputWindow(final Rectangle rectangle)
			throws UnableToSetParameterException, InvalidParameterException {
		if (rectangle == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		if (!natSetVideoOutputWindow(rectangle.x, rectangle.y, rectangle.width,
				rectangle.height)) {
			throw new UnableToSetParameterException(0, "Failed");
		}
	}

	/**
	 * Set the size and position of the Video output Window.
	 * 
	 * @param p
	 *            Top-left corner of output window.
	 * @param d
	 *            Size of output window.
	 * 
	 * @return <code>true</code> if the Window position is valid and output is
	 *         set, <code>false</code> if the window output could not be set.
	 * @throws UnableToSetParameterException
	 */
	public void setVideoOutputWindow(final Point p, final Dimension d)
			throws UnableToSetParameterException, InvalidParameterException {
		if (p == null || d == null) {
			throw new InvalidParameterException(0, "Null object");
		}
		if (!natSetVideoOutputWindow(p.x, p.y, d.height, d.width)) {
			throw new UnableToSetParameterException(0, "Failed");
		}
	}

	/**
	 * Set the size and position of the Video output Window, and move there in
	 * steps: if the output video window is enabled, move the window linearly
	 * from the current position towards the specified position and size in the
	 * specified number of steps and apply scaling as appropriate. If the output
	 * video window is disabled, just set the output window coordinates and
	 * size.
	 * 
	 * If width and height are 0, the window will be full-screen.
	 * 
	 * @param r
	 *            output rectangle.
	 * @param steps
	 *            number of steps taken to move the window
	 * @throws UnableToSetParameterException
	 *             if the window output could not be set.
	 */
	public void moveVideoOutputWindow(final Rectangle r, final int steps)
			throws UnableToSetParameterException, InvalidParameterException {
		if (r == null || steps < 0) {
			throw new InvalidParameterException(0, "Invalid parameter");
		}
		if (!natMoveVideoOutputWindow(r.x, r.y, r.width, r.height, steps)) {
			throw new UnableToSetParameterException(0, "Failed");
		}
	}

	/**
	 * Set the size and position of the Video output Window, and move there in
	 * steps: if the output video window is enabled, move the window linearly
	 * from the current position towards the specified position and size in the
	 * specified number of steps and apply scaling as appropriate. If the output
	 * video window is disabled, just set the output window coordinates and
	 * size.
	 * 
	 * If width and height are 0, the window will be full-screen.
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
	public void moveVideoOutputWindow(final Point p, final Dimension d,
			final int steps) throws UnableToSetParameterException,
			InvalidParameterException {
		if (p == null || d == null || steps < 0) {
			throw new InvalidParameterException(0, "Invalid Parameter");
		}
		if (!natMoveVideoOutputWindow(p.x, p.y, d.width, d.height, steps)) {
			throw new UnableToSetParameterException(0, "failed");
		}
	}

	/**
	 * Set the video input window to use all available video data.
	 * 
	 * @throws UnableToSetParameterException
	 *             if the video input window was failed to set
	 */

	public void setVideoInputFullSource() throws UnableToSetParameterException {
		if (!natSetVideoInputWindow(0, 0, 32768, 32768)) {
			throw new UnableToSetParameterException(0, "Failed");
		}
	}

	/**
	 * Get the Video Standard
	 */
	public int getVideoStandardType() {
		return videoStandardType;
	}

	/**
	 * Application can set the value of Video Standard according to Line
	 * Standards.These are the line standards and corrosponding values of video
	 * standards. 
	 * 1)625 Line Standard                    2)525 Line Standard
	 *   PAL_BG									NTSC_M
	 *   PAL_I									PAL_M
	 *   PAL_N									SECAM_M
	 *   SECAM									PAL_525
	 *   NTSC_625
	 *   PAL_DK
	 *   PAL_H
	 *   SECAM_BG
	 *   SECAM_DK
	 * 
	 * @param videoStandardType
	 *            Video Standards which you want to set according to Line
	 *            Standards See the VideoStandardType Values
	 * @throws InvalidParameterException
	 *             if the VideoStandards is not correct according to line
	 *             standards.
	 */

	public void setVideoStandardType(final int videoStandardType)
			throws InvalidParameterException {
		if ((videoStandardType < VideoStandardType.PAL_BG)
				|| (videoStandardType > VideoStandardType.SECAM_DK)) {
			throw new InvalidParameterException(0, "Invalid Video Standad");
		}

		this.videoStandardType = videoStandardType;
		commitMask |= COMMIT_VIDEO_STANDARD_TYPE_MASK;
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return commitMask;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setVideoControl method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	public void setTransientDisplayFormat(final int transientDisplayFormat)
			throws InvalidParameterException, UnableToSetParameterException {
		if ((transientDisplayFormat < DisplayModeType.HORIZ_EXPANSION)
				|| (transientDisplayFormat > DisplayModeType.FIT_TO_SCREEN)) {
			throw new InvalidParameterException(0, "Invalid Display Format");
		}
		if ((natSetTransientDisplayFormat(transientDisplayFormat)) == JNI.ERROR)
			throw new UnableToSetParameterException(0, "Failed");
	}

	public int getTransientDisplayFormat() throws ControlException {
		int transientDisplayFormat = JNI.ERROR;
		transientDisplayFormat = natGetTransientDisplayFormat();
		if (transientDisplayFormat == JNI.ERROR) {
			throw new ControlException(ControlException.GET_OPERATION_FAILED);
		}
		return transientDisplayFormat;
	}

	public VideoOutputGroup[] getVideoOutputGroups() throws ControlException {
		VideoOutputGroupImpl[] videoOutputGroups;
		int noOfGroups = JNI.ERROR;

		noOfGroups = natGetNoOfVideoOutputGroups();
		if (noOfGroups == JNI.ERROR) {
			throw new ControlException(ControlException.GET_OPERATION_FAILED);
		}

		videoOutputGroups = new VideoOutputGroupImpl[noOfGroups];

		for (int i = 0; i < noOfGroups; i++) {
			videoOutputGroups[i] = new VideoOutputGroupImpl();
		}

		if (natGetVideoOutputGroups(videoOutputGroups, noOfGroups) == JNI.ERROR) {
			throw new ControlException(ControlException.GET_OPERATION_FAILED);
		}

		return videoOutputGroups;
	}

	public void setActiveOutputPorts(final int portMasks)
			throws ControlException {
		//[FEATURE_HDSUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (portMasks < DVI_PORT_MASK || portMasks > ALL_PORT_MASK) {
				throw new IllegalArgumentException();
			}
			if (natSetActiveOutputPorts(portMasks) == JNI.ERROR) {
				throw new ControlException(
						ControlException.SET_OPERATION_FAILED);
			}
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	public int getActiveOutputPorts() throws ControlException {
		int portMasks = JNI.ERROR;

		//[FEATURE_HDSUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			portMasks = natGetActiveOutputPorts();
			if (portMasks == JNI.ERROR) {
				throw new ControlException(
						ControlException.GET_OPERATION_FAILED);
			}
			return portMasks;
		} else
		//[FEATURE_HDSUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	/**
	 * VideoControl.setTVType will be used to set the TVType TV_TYPE_SD or
	 * TV_TYPE_HD in NVRAM.Manager needs to call this API to store the setting
	 * in NVRAM
	 * 
	 * @link VideoControl.java
	 */
	public void setTVType(final int tvType) throws IllegalArgumentException {

		if (tvType < VideoControl.TV_TYPE_SD
				|| tvType > VideoControl.TV_TYPE_HD) {
			throw new IllegalArgumentException();
		}
		this.tvType = tvType;
		commitMask |= COMMIT_TV_TYPE_MASK;
	}

	/**
	 * Returns the tvType as TV_TYPE_SD or TV_TYPE_HD
	 * 
	 * @link VideoControl.java
	 */
	public int getTVType() {
		return tvType;
	}

	/* Native Functions */

	private static native void natChangeVideoState(boolean enable);

	public static native boolean natSetVideoInputWindow(int panX, int panY,
			int horiz, int vert);

	public static native boolean natSetVideoOutputWindow(int x, int y, int w,
			int h);

	public static native boolean natMoveVideoOutputWindow(int x, int y, int w,
			int h, int steps);

	private static native int natSetTransientDisplayFormat(
			int transientDisplayFormat);

	private static native int natGetTransientDisplayFormat();

	private static native int natGetNoOfVideoOutputGroups();

	private static native int natGetVideoOutputGroups(
			VideoOutputGroup[] opGroups, int length);

	//[FEATURE_HDSUPPORT_START]//
	private static native int natSetActiveOutputPorts(int portMask);

	private static native int natGetActiveOutputPorts();
	//[FEATURE_HDSUPPORT_END]//
}
