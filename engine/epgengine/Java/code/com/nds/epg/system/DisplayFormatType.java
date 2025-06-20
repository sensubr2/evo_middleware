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
 *  Project Name        :  EPGEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  DisplayFormatType.java                    				*
 *  Author              :  Sachin Rakshe                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Describe the display format types supported.					*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * <p>
 * DisplayFormatType interface
 * </p>
 * Interface values describe the supported Display Formats.
 */


public interface DisplayFormatType {

	/**
	 * Application can set Display format as Pass Through.
	 * <p>
	 * Mode indicates that no formatting has to be applied by STB.
	 * Input video is passed directly to output
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_PASS_THROUGH = 20;

	/**
	 * Application can set Display format as Letter Box.
	 * <p>
	 * This mode applies only for 16:9 video on 4:3 displays.
	 * STB will select the complete input video and add black bars
	 * on top and bottom to convert it into 4:3 aspect ratio
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_LETTER_BOX = 21;

	/**
	 * Application can set Display format as Pillar Box.
	 * <p>
	 * This mode applies only for 4:3 video on 16:9 displays.
	 * STB will select the complete input video and black bars
	 * to left and right of video to convert to 16:9 aspect ratio
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_PILLAR_BOX = 22;


	/**
	 * Application can set Display format as Fit to Screen.
	 * <p>
	 * Mode indicates that STB has to select the complete input video,
	 * but squeeze or expand the image to fit into the display device’s
	 * aspect ratio
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_FIT_TO_SCREEN = 23;



	/**
	 * Application can set Display format as center cut 12.5%.
	 * <p>
	 * When application selects center cut 12.5% option,STB formats the video
	 * by cutting 12.5% of top & bottom or left & right of the input video
	 * depending on the input and output video aspect ratios. The altered video
	 * will be displayed in full screen in the aspect ratio of the display device
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT = 24;


	/**
	 * Application can set Display format as center cut 6.25%.
	 * <p>
	 * When application selects center cut 6.25% option,STB formats the video
	 * by cutting 6.25% of top & bottom or left & right of the input video
	 * depending on the input and output video aspect ratios. The altered video
	 * will be displayed in full screen in the aspect ratio of the display device
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT = 25;


	/**
	 * Application can set Display format as center cut 3.125%.
	 * <p>
	 * When application selects center cut 3.125% option,STB formats the video
	 * by cutting 3.125% of top & bottom or left & right of the input video
	 * depending on the input and output video aspect ratios. The altered video
	 * will be displayed in full screen in the aspect ratio of the display device
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT = 26;

	/**
	 * Application can set Display format as CENTER_CUT_TO_14_9_AND_BLACK_BARS.
	 * <p>
	 * If this mode applied for 16:9 video on 4:3 displays.
	 * It converts 16:9 input to 14:9 and down scale it to 4:3
	 * STB will select the complete input video and add black bars
	 * on top and bottom to convert it into 4:3 aspect ratio
	 *
	 * If this mode applied for 4:3 video on 16:9 displays.
	 * It converts 4:3 input to 14:9 and up scale it to 16:9
	 * STB will select the complete input video and add black bars
	 * on left and right to convert it into 16:9 aspect ratio
	 * </p>
	 */
	public static final int DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS = 27;
}
