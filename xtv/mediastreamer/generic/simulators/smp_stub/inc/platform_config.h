/* PLATFORM_CONFIG.H
 *   Master platform configuration header file
 */

#undef USER_PARAM_CHECK

	/* NDS CES Demo surface sequence
	 *   Still, Video, OSD1, OSD2
	 * Vs.
	 *   Still, Video1, Video2, OSD, ...
	 */
//#define NDS_UK_SURFACE_LAYOUT
    /*
 * Uncomment the next line to enable sanity-checking of function input values.
 * This is technically outside of the CDI spec.
     */
#define USER_PARAM_CHECK

	/* analogueoutput	*/
#define NUM_AUDIO_OUTPUT_DEVICES (2)
#define NUM_DENC_DEVICES		 (2)	
#define NUM_SCART_DEVICES		 (1)	/* NB: None			    */
#define NUM_REMOD_DEVICES        (1)	/* NB: None				*/
#define NUM_HDDAC_DEVICES		 (1)	
#define NUM_AVMIXER_DEVICES      (1)
#define NUM_AVOUTLET_DEVICES \
	     ( NUM_STEREOAUDIOCINCH_DEVICES + NUM_MULTICHANNELAUDIOCINCH_DEVICES + \
	       NUM_CVBSCINCH_DEVICES + NUM_YUVCINCH_DEVICES + \
	       NUM_RGBCINCH_DEVICES  + NUM_USHIDEN_DEVICES )

		/* -- avoutlet */
#define NUM_STEREOAUDIOCINCH_DEVICES        (1)		
#define NUM_MULTICHANNELAUDIOCINCH_DEVICES  (1)
#define NUM_CVBSCINCH_DEVICES				(1)
#define NUM_YUVCINCH_DEVICES				(1)
#define NUM_RGBCINCH_DEVICES				(1)
#define NUM_USHIDEN_DEVICES                 (1)

#define NUM_INPUT_USHIDEN_DEVICES    (1)
#define NUM_INPUT_YUV_DEVICES        (1)
#define NUM_INPUT_RGB_DEVICES        (1)
#define NUM_INPUT_CVBS_DEVICES       (1)
#define NUM_INPUT_AUDI2S_DEVICES     (2)

#define NUM_AVINLET_DEVICES \
            (NUM_INPUT_USHIDEN_DEVICES + \
             NUM_INPUT_YUV_DEVICES + \
             NUM_INPUT_RGB_DEVICES + \
             NUM_INPUT_CVBS_DEVICES + \
             NUM_INPUT_AUDI2S_DEVICES)

	/* audiopostdecoder */
#define NUM_AUDIOMIXER_DEVICES           (2)
#define NUM_AUDIOPOSTPROCESSOR_DEVICES   (1)
#define NUM_AUDIOPOSTPROCESSOR_CONNECTIONS (1)

	/* ci		*/
	/* comm		*/
#define NUM_SERIAL_DEVICES (1)

	/* decoder */
#define NUM_AUDIODECODER_DEVICES (3)
#define NUM_VIDEODECODER_DEVICES (3)
#define NUM_IMAGEDECODER_DEVICES (1)

	/* digitaloutput */
#define NUM_SPDIFFORMATTER_DEVICES (1)
#define NUM_HDMI_DEVICES		 (1)
#define NUM_DVI_DEVICES		     NUM_HDMI_DEVICES

        /* digitiser */
#define NUM_DIGITISER_DEVICES (1)
#define NUM_DIGITISER_CONNECTIONS (4)

	/* demux	*/
#define NUM_DEMUX_DEVICES		 (5)
#define NUM_DEMUX_DEVICES_WITH_RASP		 (5)

	/* frontend */
#define NUM_FRONTEND_DEVICES	 (2)

	/* graphics */
#define NUM_BLENDER_DEVICES		 (2)	
#define NUM_BLITTER_DEVICES		 (1)
#define NUM_SURFACE_DEVICES		 (4)	/* Still1, Video1, Video2, OSD1 ... -- or
										 * Still, Video, OSD1, OSD2 */
/* Later --	add for 2nd blender
 * #define NUM_SURFACE_DEVICES	 (8)	// [S1, V1, V2, O1], [S2, V3, V4, O2]
 */
	/* Zlist depth per CDI Spec */
#define BLENDER_ZLIST_SIZE		 (32)

	/* LNB */
#define NUM_LNB_DEVICES	 		 (2)

    /* Smart Card Reader */
#define NUM_SCREADER_DEVICES     (1)

	/* nvmem (memory)	*/
#define NUM_NVMEM_DEVICES        (1)
#define NUM_CONTIGUOUSMEMORY_DEVICES (1)

	/* sync (aka clocksync) */
#define NUM_CLOCKSYNC_DEVICES	 (2)
