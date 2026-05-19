/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  A3
*  Task/Module Name    :  HDTV API interface functions
*  File Name           :  hdtvapi.h
*  Author              :  Rich Meston
*  Originated          :  18/03/2005

*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   umeshns  $$Date:   May 15 2007 21:55:12  $
*
******************************************************************************/

#ifndef APIHDTV_H_INCLUDED
#define APIHDTV_H_INCLUDED

/*! \file apihdtv.h
 *  \brief API for High Definition TV (HDTV) module
 *
 *  This provides the HDTV API to the application to enable & disable ports, change resolution,
 *  change aspect ratio, set preferred video resolutions etc.
 *
 */


/*! \ingroup apihdtv_enums
 * @{
 */

/*! \brief AV output port type */
typedef enum av_output_port
{
    DVI_AV_PORT     = 0,
    HDMI_AV_PORT    = 1,
    RGBHV_AV_PORT   = 2,
    YPrPb_AV_PORT   = 3,
    SD_AV_PORT      = 4
} AV_OUTPUT_PORT;


/*! \brief AV port connection status */
typedef enum connection_status
{
    DEVICE_NOT_CONNECTED = 0,
    DEVICE_CONNECTED_NOT_REPEATER = 1,
    DEVICE_CONNECTED_REPEATER = 2
} CONNECTION_STATUS;

/*! \brief HDCP sink status - sink is usually a TV */
typedef enum hdcp_sink_status
{
    NON_HDCP_DEVICE = 0,
    COMPLIANT_HDCP_DEVICE = 1
} HDCP_SINK_STATUS;


/*! \brief HDCP support status */
typedef enum hdcp_support
{
    HDCP_UNKNOWN = 0,		/* Make sure the init value is 0 */
    HDCP_UNSUPPORTED = 1,
    HDCP_SUPPORTED = 2
} HDCP_SUPPORT;

/*! \brief HDMI CEC control type */
typedef enum
{
    HDMI_CEC_ENABLE,           /*!< Controls user policy for CEC master enable */
    HDMI_CEC_ONE_TOUCH_ENABLE, /*!< Controls user policy for One Touch Play enable */
    HDMI_CEC_UNDEFINED         /*!< Invalid / sentinel value */
} HDMI_CEC_CONTROL_TYPE;

/*! @} */

/*! \ingroup apihdtv_defines
 * @{
 */

#define MAX_ALT_RESOLUTIONS (3)                       /*!< A maximum of 3 alternate resolutions are supported */
#define DVI_PORT_BITMASK    ( 1 << DVI_AV_PORT )      /*!< Bit Mask for Digital Video Interface AV Output Port */
#define HDMI_PORT_BITMASK   ( 1 << HDMI_AV_PORT )
                                      /*!< Bit Mask for High Defintion Multimedia Interface AV Output Port */
#define RGBHV_PORT_BITMASK  ( 1 << RGBHV_AV_PORT )
                                      /*!< Bit Mask for RGB Horizontal and Vertical sync AV Output Port */
#define YPrPb_PORT_BITMASK  ( 1 << YPrPb_AV_PORT )    /*!< Bit Mask for YPrPb AV Output Port */
#define SD_PORT_BITMASK     ( 1 << SD_AV_PORT )       /*!< Bit Mask for Standard Definition AV Output Port */

#define MAX_EDID_SIZE_IN_BYTES        (512)           /*!< Maximum size of EDID Data of an AV Port */

/*! @} */

/*! \ingroup apihdtv_typedefs
 * @{
 */

/*! \brief Specifies the alternate resolutions to use if a particular resolution is not available */
typedef struct resolution_priorities
{
    DISPLAY_RESOLUTION  resolution[MAX_ALT_RESOLUTIONS];
} RESOLUTION_PRIORITIES;

/*! \brief Contains HDTV diagnostic information */
typedef struct port_diags_dvi_hdmi
{
    CONNECTION_STATUS connection_status;
    BOOLEAN hdcp_enabled;
    HDCP_SINK_STATUS sink_status;
    USHORT video_horizontal_lines;
    USHORT video_vertical_lines;
    UBYTE video_scan_rate;
    ASPECT_RATIOS video_aspect_ratio;
    BOOLEAN video_progressive;
} PORT_DIAGS_DVI_HDMI;

/*! \brief Contains HDTV diagnostic information for a specific port */
typedef struct av_port_diags
{
    AV_OUTPUT_PORT port_type;
    union
    {
        PORT_DIAGS_DVI_HDMI dvi_hdmi;
    } port;
} AV_PORT_DIAGS;

/*! \brief Specifies a video mode in terms of the resolution and refresh rate and
           whether it is an optimal mode for the connected TV */
typedef struct video_mode_ext
{
    VIDEO_MODE  video_mode;
    BOOLEAN     optimal_mode;
} VIDEO_MODE_EXT;

/*! \brief A bitmap representing the available ports. See bitmask definitions
 * starting with \ref DVI_PORT_BITMASK */
typedef USHORT  AVAIL_AV_PORTS;

/*! @} */

/* ----------------------------- HDTV Events [START] --------------------------------- */
/*! \ingroup apievents_hdtv
 * @{
 */

#define EV_HDCP_STATUS                      (HDTV_EVENT_START + 0)
                        /*!< Event sent when the HDCP status of the HDMI port changes */
#define EV_HDMI_DVI_HOTPLUG                 (HDTV_EVENT_START + 1)
                        /*!< Event sent when a HDMI/DVI cable is connected to or disconnected from a port */
#define EV_AV_PORT_VIDEO_MODES_READY        (HDTV_EVENT_START + 2)
                        /*!< Event sent when the available video resolutions are ready to be read i.e. when
                             EEDID blocks have been read over the HDMI.HDMI */
#define EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION (HDTV_EVENT_START + 3)
                        /*!< Event sent when resolution selection procedure cannot resolve to a specific resolution */
#define EV_RESOLUTION_CHANGED               (HDTV_EVENT_START + 4)
                        /*!< Event sent when the output resolution on a port has changed */

#define EV_HDR_VIDEO_NOT_SUPPORTED           (HDTV_EVENT_START + 5)
                        /*!< Event sent when the input video stream HDR type is not supported by TV. */

/*! @} */

/*! \ingroup apihdtv_typedefs
 * @{
 */
 
/*! \brief Payload for EV_HDCP_STATUS. See HDTV event  \ref EV_HDCP_STATUS*/
typedef struct pl_content_protection_status
{
    AV_OUTPUT_PORT port;
    HDCP_STATUS status;
} PL_CONTENT_PROTECTION_STATUS;

/*! \brief Payload for EV_HDMI_DVI_HOTPLUG event. See HDTV event  \ref EV_HDMI_DVI_HOTPLUG*/
typedef struct pl_hdmi_dvi_hotplug
{
    AV_OUTPUT_PORT port;
    BOOLEAN hotplug;
} PL_HDMI_DVI_HOTPLUG;

/*! \brief Payload for EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION event. See HDTV event
 * \ref EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION*/
typedef struct pl_hdmi_dvi_incompatible_resolution
{
    AV_OUTPUT_PORT port;
    DISPLAY_RESOLUTION video_resolution;
} PL_HDMI_DVI_INCOMPATIBLE_RESOLUTION;

/*! \brief Payload for EV_RESOLUTION_CHANGED. See HDTV event  \ref EV_RESOLUTION_CHANGED*/
typedef struct pl_resolution_changed
{
    AV_OUTPUT_PORT port;
    DISPLAY_RESOLUTION video_resolution;
} PL_RESOLUTION_CHANGED;

/*! @} */

/* ----------------------------- HDTV Events [END] --------------------------------- */

/*! \ingroup apihdtv_functions
 * @{ 
 */
/*******************************************************************************
 *
 *  Function Name : APIGetAVOutputPorts
 *
 ******************************************************************************/
/*!
 *  \brief         Returns a bitmap indicating the available AV ports
 *
 *  \param[out]    av_output_ports        - Pointer to output port bitmap storage
 *
 *  \return        OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVOutputPorts(AVAIL_AV_PORTS *av_output_ports);

/*******************************************************************************
 *
 *  Function Name : APIEnableAVOutputPort
 *
 ******************************************************************************/
/*!
 *  \brief          Enable/disable a specific output AV port
 *
 *  \param[in]      port                  - The port to be enabled/disabled
 *  \param[in]      enable                - TRUE = enable the port,
 *                                          FALSE = disable the port
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIEnableAVOutputPort(AV_OUTPUT_PORT port, BOOLEAN enable);

/*******************************************************************************
 *
 *  Function Name : APIGetAVOutputPortStatus
 *
 ******************************************************************************/
/*!
 *  \brief          Gets the status of the specified AV port
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     enabled               - The state of the port
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVOutputPortStatus(AV_OUTPUT_PORT port, BOOLEAN *enabled);

/*******************************************************************************
 *
 *  Function Name : APIGetNumAVPortVideoModes
 *
 ******************************************************************************/
/*!
 *  \brief          Get the number of video modes supported by the device on
 *                  this port.For composite and component ports only 1 default
 *                  mode will be returned.For a HDMI port the number of modes
 *                  returned will depend on the contentof the EEDID blocks.
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     num_video_modes       - The number of video modes supported
 *  \param[out]     ready                 - Indicates if the data is valid or not
 *                                          (for polled E-EDID acquisition)
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetNumAVPortVideoModes(AV_OUTPUT_PORT port, USHORT *num_video_modes, BOOLEAN *ready);

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortVideoMode
 *
 ******************************************************************************/
/*!
 *  \brief          Gets a referenced video mode definition structure
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[in]      video_mode_num        - The number of the video mode to get
 *                                          (0-num_video_modes-1)
 *  \param[out]     video_mode            - The returned video mode
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVPortVideoMode(AV_OUTPUT_PORT port, USHORT video_mode_num, VIDEO_MODE_EXT *video_mode);

/*******************************************************************************
 *
 *  Function Name : APISetAVPortPrefVideoModes
 *
 ******************************************************************************/
/*!
 *  \brief          Sets the preferred video modes for this port
 *
 *                  This is the set of resolutions that the user has selected
 *                  in the UI.If, for example, native mode is on this list will
 *                  constrain what output resolution can be set.
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[in]      num_video_modes       - Number of preferred video modes
 *  \param[in]      user_video_modes      - An array of video modes
 *                                          (size is num_video_modes)
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetAVPortPrefVideoModes(AV_OUTPUT_PORT port, USHORT num_video_modes, const VIDEO_MODE *user_video_modes);

/*******************************************************************************
 *
 *  Function Name : APISetAVPortResolutionPriorities
 *
 ******************************************************************************/
/*!
 *  \brief          Sets the priorities for a list of alternative resolutions if
 *                  a specified resolution is not supported by the hardware or
 *                  the user has specified it should not be used.
 *
 *                  If an output resolution is not available then alternative 
 *                  resolutions will be tried in the order specified.
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[in]      input_resolution      - The resolution to which the alternative
 *                                          apply
 *  \param[in]      res_priorities        - An array of alternative resolutions
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetAVPortResolutionPriorities(AV_OUTPUT_PORT port, DISPLAY_RESOLUTION input_resolution, const RESOLUTION_PRIORITIES *res_priorities);

/*******************************************************************************
 *
 *  Function Name : APISetAVPortResolution
 *
 ******************************************************************************/
/*!
 *  \brief          Sets the output resolution for this port.
 *
 *                  This function applies a set of rules based on supported and
 *                  preferred modes and alternative resolutions to determine the
 *                  final mode set.
 *                  NOTE :  THIS MAY NOT BE THE MODE REQUESTED.
 *
 *                  To enable native mode i.e. output resolution changes according
 *                  to video's resolution and the preferred videos, set the 
 *                  resolution and refresh_rate to DR_PASS_THROUGH and 
 *                  RF_PASS_THROUGH respectively.
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[in]      mode                  - The mode to attempt to set
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE mode);

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortResolutions
 *
 ******************************************************************************/
/*!
 *  \brief          Gets the actual output resolution of a port
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     mode                  - The current video mode applied
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE *mode);

/*******************************************************************************
 *
 *  Function Name : APISetAVPortAspectRatio
 *
 ******************************************************************************/
/*!
 *  \brief          Sets the aspect ratio for the specified port
 *
 *  \param[in]      port                   - The port this function applies to
 *  \param[in]      display_type           - The aspect ratio to apply to the
 *                                           display
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetAVPortAspectRatio(AV_OUTPUT_PORT port, TV_ASPECT_RATIOS display_type);

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortAspectRatio
 *
 ******************************************************************************/
/*!
 *  \brief          Gets the aspect ratio for the specified port
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     display_type          - The aspect ratio currently applied
 *                                          to the port
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVPortAspectRatio(AV_OUTPUT_PORT port, TV_ASPECT_RATIOS *display_type);

/*******************************************************************************
 *
 *  Function Name : APISetAVPortDisplayFormat
 *
 ******************************************************************************/
/*!
 *  \brief          Sets the display format for the specified port
 *
 *  \param[in]      port                   - The port this function applies to
 *  \param[in]      display_mode           - The display mode to apply to the port
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetAVPortDisplayFormat(AV_OUTPUT_PORT port, DISPLAY_MODE display_mode);

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortDisplayFormat
 *
 ******************************************************************************/
/*!
 *  \brief          Gets the current display format for the specified port
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     display_mode          - The currently applied display mode
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVPortDisplayFormat(AV_OUTPUT_PORT port, DISPLAY_MODE *display_mode);

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortHDCPStatus
 *
 ******************************************************************************/
/*!
 *  \brief          Gets the HDCP status of the port
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     cp_status             - The HDCP status of the port
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVPortHDCPStatus(AV_OUTPUT_PORT port, HDCP_STATUS *cp_status);

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortHotPlugStatus
 *
 ******************************************************************************/
/*!
 *  \brief          Returns the hot plug status of the connection
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     connected             - State of the connection (TRUE =
                                            connected,FALSE = disconnected)
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVPortHotPlugStatus(AV_OUTPUT_PORT port, BOOLEAN *connected);

/*******************************************************************************
 *
 *  Function Name : APIGetAVPortDiagnostics
 *
 ******************************************************************************/
/*!
 *  \brief          Returns diagnostic information about the specified port
 *
 *  \param[in]      port                  - The port this function applies to
 *  \param[out]     diagnostics           - Output diagnostic information structure
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetAVPortDiagnostics(AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics);

/*******************************************************************************
 *
 *  Function Name : APISetScreenOffset
 *
 ******************************************************************************/
/*!
 *  \brief          Offsets the complete screen position (all layers) on all ports
 *
 *  \param[in]      horizontal, vertical  - Screen offset in pixels (signed)
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetScreenOffset(SHORT horizontal, SHORT vertical);

/*******************************************************************************
 *
 *  Function Name : APIGetBslResolution
 *
 ******************************************************************************/
/*!
 *  \brief          Gets the last set resolution from the BCCA area of NVRAM
 *
 *  \param[out]     display_resolution    - the current video mode applied
 *
 *  \return         OK, ERROR or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetBslResolution(DISPLAY_RESOLUTION *display_resolution);


/*******************************************************************************
 *
 *  Function Name : APISetAudioDelay
 *
 ******************************************************************************/
/*!
 *  \brief          Set the audio delay to the given value.
 *
 *  \param[in]     audio_delay           - Delay in millisecond.
 *  \param[in]     output                - Type of Output.
 *
 *  \return         OK, ILLEGAL_FEATURE, ILLEGAL_PARAMETER or NOT_OK.
 *
 ******************************************************************************/
 STATUS APISetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay);

/*******************************************************************************
 *
 *  Function Name : APISetAudioDelay
 *
 ******************************************************************************/
/*!
 *  \brief          Set the audio delay to the given value.
 *
 *  \param[in]     audio_delay           - Delay in millisecond.
 *
 *  \return         OK, ILLEGAL_FEATURE, ILLEGAL_PARAMETER or NOT_OK.
 *
 ******************************************************************************/
STATUS APISetAudioDelay(USHORT audio_delay);




/*******************************************************************************
 *
 *  Function Name : APISetConstrainedImageSize
 *
 ******************************************************************************/
/*!
 *  \brief          To set HDMI constrain image size
 *
 *  \param[in]      Port	              - Constrain image size for the port
 *  \param[in]      horizontal            - Width of the constrain image size
 *  \param[in]      vertical              - Height of the constrain image size
 *
 *  \return         OK, NOT_OK, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APISetConstrainedImageSize(AV_OUTPUT_PORT port, USHORT horizontal, USHORT vertical);

/*******************************************************************************
 *
 *  Function Name : APIGetVideoConfig
 *
 ******************************************************************************/
/*!
 *  \brief          To get Video Configuration Parameter
 *
 *  \param[out]      video_config      - Video configuration parameters
 *
 *  \return         OK, NOT_OK, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIGetVideoConfig(VIDEO_CONFIG *video_config);


/*******************************************************************************
 *
 *  Function Name : APIGetAVPortEDID
 *
 ******************************************************************************/
/*!
 *  \brief          To get EDID Information of the AV Port. Maximum size of EDID
 *                  data can be MAX_EDID_SIZE_IN_BYTES.
 *    
 *  \param[in]       av_port      - AV Output Port 
 *  \param[out]      edid_buffer  - Buffer to copy EDID data
 *  \param[inout]    pBuffer_len  - Length of buffer in bytes
 *
 *  \return         OK, NOT_OK, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIGetAVPortEDID (AV_OUTPUT_PORT av_port, UBYTE *edid_buffer, USHORT *pBuffer_len);
/*******************************************************************************
 *
 *  Function Name : APIGetAVPortEDIDStatus
 *
 ******************************************************************************/
/*!
 *  \brief          To get EDID Status
 *    
 *  \param[in]       av_port      - AV Output Port 
 *  \param[out]      edid_status  - Status of Edid, 
 *                   TRUE when EDID data is available for the port
 *                   FALSE when EDID data is not acquired for the port.
 *
 *  \return         OK, NOT_OK
 *
 ******************************************************************************/
STATUS APIGetAVPortEDIDStatus (AV_OUTPUT_PORT av_port, BOOLEAN *edid_status);

/*! @} */

/*! \ingroup apihdtv_functions
 * @{
 */

/******************************************************************************
 *
 *  Function Name : APIHDMICECControl
 *
 ******************************************************************************/
/*!
 *  \brief          Controls HDMI CEC user policy via Core→SHIM bridge.
 *
 *  \param[in]      hdmi_cec_control_type   - Type of CEC control to apply
 *  \param[in]      hdmi_cec_control_state  - TRUE to enable, FALSE to disable
 *
 *  \return         OK, ERROR
 *
 ******************************************************************************/
STATUS APIHDMICECControl(HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                         BOOLEAN hdmi_cec_control_state);

/*! @} */

#endif /* APIHDTV_H_INCLUDED */


