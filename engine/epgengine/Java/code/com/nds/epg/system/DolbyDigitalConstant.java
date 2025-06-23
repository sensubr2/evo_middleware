package com.nds.epg.system;

/**
 * This class has the defination of all the constant fields related to Dolby
 * Digital. Usage of this fields can be --- value returned by the get methods of
 * Dolby Digital can be verified, setting of client's different requirements
 * related to Dolby settings.
 *
 */
public interface DolbyDigitalConstant {

	/**
	 * This field tells, there is no support of Audio device interface
	 */
	public static final int AUDIODEVICE_SUPPORT_NOT_AVAILABLE = 0x0000;

	/**
	 * This field tells, Audio device interface support is present and it can only produce
	 * decoded(downmixed) PCM output
	 */
	public static final int AUDIODEVICE_SUPPORT_DECODED_PCM_ONLY  = 0x0001;

	/**
	 * This field tells, Audio device interface support is present and it supports both
	 * decoded(downmixed) PCM and undecoded AC3 output
	 */
	public static final int AUDIODEVICE_SUPPORT_BOTH_DECODED_PCM_AND_UNDECODED_AC3  = 0x0002;

	/** ********************************************************************************** */

	/**
	 * This field tells, no line (stereo, mono) and Rf ouptut support
	 */
	public static final int DOLBYDIGITAL_OUTPUT_SUPPORT_NOT_AVAILABLE = 0x0010;

	/**
	 * This field tells, supports only Stereo and Rf
	 */
	public static final int DOLBYDIGITAL_OUTPUT_SUPPORT_BOTH_STEREO_AND_RF = 0x0011;

	/**
	 * This field tells, supports only Stereo and Mono
	 */
	public static final int DOLBYDIGITAL_OUTPUT_SUPPORT_BOTH_STEREO_AND_MONO = 0x0012;

	/**
	 * This field tells, supports only Mono and Rf
	 */
	public static final int DOLBYDIGITAL_OUTPUT_SUPPORT_BOTH_MONO_AND_RF = 0x0013;

	/**
	 * This field tells, supports all (stereo, mono and rf)
	 */
	public static final int DOLBYDIGITAL_OUTPUT_SUPPORT_ALL = 0x0014;

	/** ********************************************************************************** */

	/**
	 * This field is prefering Dolby Digital audio stream as an input to the Box
	 * if it is available, if not it will use a standard MPEG audio stream.
	 */
	public static final int AUDIO_PREFERENCE_DOLBYDIGITAL = 0x0020;

	/**
	 * This field is prefering MPEG audio stream as an input to the Box if it is
	 * available, if not select Dolby Digital audio stream
	 */
	public static final int AUDIO_PREFERENCE_MPEG = 0x0021;

	/**
	 * Never use Dolby Digital audio stream as an input, even if no MPEG is
	 * available
	 */
	public static final int AUDIO_PREFERENCE_DOLBYDIGITAL_DISABLE = 0x0022;

	/**
	 * Only use Dolby Digital audio stream as an input, even if an MPEG stream
	 * exists
	 */
	public static final int AUDIO_PREFERENCE_DOLBYDIGITAL_ONLY = 0x0023;

	/** ********************************************************************************** */

	/**
	 * On setting of this field, client can configure audio output to sound best
	 * on direct (line mono) output.
	 */
	public static final int DOLBYDIGITAL_OUTPUT_LINE_MONO = 0x0030;

	/**
	 * On setting of this field, client can configure audio output to sound best
	 * on direct (line stereo) output.
	 */
	public static final int DOLBYDIGITAL_OUTPUT_LINE_STEREO = 0x0031;

	/**
	 * On setting of this field, client can configure audio output to sound best
	 * on RF.
	 */
	public static final int DOLBYDIGITAL_OUTPUT_RF = 0x0032;

	/** ********************************************************************************** */
	/**
	 * On setting of this field, client can configure IEC958 (S/PDIF) to produce
	 * decoded(downmixed) audio output
	 *
	 * @deprecated please use new constant {@link #DOLBYDIGITAL_OUTPUT_DECODED_PCM}
	 */
	public static final int DOLBYDIGITAL_IEC958_OUTPUT_DECODED_PCM = 0x0040;

	/**
	 * On setting of this field, client can configure IEC958 (S/PDIF)to produce raw Dolby
	 * Digital data directly from the transport stream.
	 *
	 * @deprecated please use new constant {@link #DOLBYDIGITAL_OUTPUT_UNDECODED_AC3}
	 */
	public static final int DOLBYDIGITAL_IEC958_OUTPUT_UNDECODED_AC3 = 0x0041;

	/**
	 * On setting of this field, client can configure Audio device (S/PDIF or HDMI) to produce
	 * decoded(downmixed) audio output
	 */
	public static final int DOLBYDIGITAL_OUTPUT_DECODED_PCM = 0x0040;

	/**
	 * On setting of this field, client can configure Audio device (S/PDIF or HDMI)to produce raw Dolby
	 * Digital data directly from the transport stream.
	 */
	public static final int DOLBYDIGITAL_OUTPUT_UNDECODED_AC3 = 0x0041;

	/**
	 * On setting of this field, client can configure Audio device (only  HDMI)to produce raw Dolby
	 * Digital data directly from the transport stream.
	 */
	public static final int DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS = 0x0042;

	/**
	 * On setting of this field, client can auto configure Audio device (based upon the edid parameters) to produce raw Dolby
	 * Digital data directly from the transport stream.
	 */
	public static final int DOLBYDIGITAL_OUTPUT_AUTO = 0x0043;    

}
