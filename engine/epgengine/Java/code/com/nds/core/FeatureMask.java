package com.nds.core;

/**
 * The <code>FeatureMask</code> is used to provide the feature
 * mask for common operation like persistent data cleanup.It can used for any
 * other use case.
 *
 */
public interface FeatureMask {
	/**
	 * The reserved for invalid case.
	 */
	public static final int FEATURE_UNKNOWN = 0;

	/**
	 * AppStore feature Mask.AppStore is a feature which enables applications to
	 * download the applications from a remote location onto STB.And also
	 * provides launching and browsing of application list available for
	 * download and downloaded applications
	 */
	public static final int FEATURE_APPSTORE = 0x00000001;

	/**
	 * EPG ADS feature Mask.EPG ADs feature is used to display Advertisement on
	 * STB.
	 */
	public static final int FEATURE_EPG_ADS = 0x00000002;

	/**
	 * Webkit is open source browser engine which used for rendering web pages
	 * in web browsers.
	 */
	public static final int FEATURE_WEBKIT = 0x00000004;

	/**
	 * FEATURE PERSIST OVERRIDE AUDIO LANGAUGE is used to persist audio
	 * languages selected by user for a particular service. On reboot the user
	 * audio selection is retained when user tunes to the that service.
	 */
	public static final int FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE = 0x00000008;
	
	/**
	 * Deletes netflix cache which will deactivate netflix account
  	 * Deactivation must restore the Netflix application to the 
  	 * original state when initially installed on the device.
	 */
	
	public static final int FEATURE_NETFLIX = 0x000000010;

	/**
	 * The MAX value of the possible Mask. This value get changes on addition of
	 * new feature mask. This max mask is used to validate the input mask value.
	 */
	public static final int FEATURE_MASK_MAX = 0x00000001F;
}
