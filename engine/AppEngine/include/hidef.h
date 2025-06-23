/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  HD Module                                           *
*  File Name           :  hidef.h                                              *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG HD settings              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   adityaa  $$Date:   Jun 05 2007 16:08:24  $ *
*                                                                             *
******************************************************************************/

#ifndef _HDTV_H_
#define _HDTV_H_

#ifdef FEATURE_HDSUPPORT
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* STATUS returned if there is HD EDID Block Error */
#define HD_EDID_BLOCK_ERROR	2

/*************************************************************************/
/* Function:     ENGAPIHIDEFSetActiveResolution                          */
/*                                                                       */
/* Description:  Sets the Active Resolution  with Core    		         */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE port, _in_ VIDEO_MODE *video_mode            */
/*************************************************************************/
STATUS
	ENGAPIHIDEFSetActiveResolution(_in_ UBYTE port, _in_ VIDEO_MODE *video_mode);

/*************************************************************************/
/* Function:     ENGAPIHIDEFGetActiveResolution                          */
/*                                                                       */
/* Description:  Gets the Active Resolution from Core                    */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:  _in_ UBYTE port, _in_ VIDEO_MODE *video_mode             */
/*************************************************************************/
STATUS
	ENGAPIHIDEFGetActiveResolution(_in_ UBYTE port, _out_ VIDEO_MODE *video_mode);

/*************************************************************************/
/* Function:     ENGAPIHIDEFGetHDPortList      		                     */
/*                                                                       */
/* Description:  Gets the available output ports on STB	                 */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _out_ USHORT *port_list                                 */
/*************************************************************************/
STATUS
	ENGAPIHIDEFGetHDPortList(_out_ USHORT *port_list);

/*************************************************************************/
/* Function:     ENGAPIHIDEFSetPreferredResolution                       */
/*                                                                       */
/* Description:  This is used to specify the user preferred output 		 */
/* 				 display modes for an AV Port to Core					 */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE port,                                        */
/*				 _in_ VIDEO_MODE * pref_video_mode, 					 */
/*				 _in_ USHORT num_video_modes                             */
/*************************************************************************/
STATUS
	ENGAPIHIDEFSetPreferredResolution(_in_ UBYTE port, _in_ VIDEO_MODE * pref_video_mode, _in_ USHORT num_video_modes);

/*************************************************************************/
/* Function:     ENGAPIHIDEFSetEnable	                                 */
/*                                                                       */
/* Description:  Sets the specified Port as Enabled or Disabled          */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   UBYTE port, BOOLEAN enable                              */
/*************************************************************************/
STATUS
	ENGAPIHIDEFSetEnable(UBYTE port, BOOLEAN enable);


/*************************************************************************/
/* Function:     ENGAPIHIDEFSetAspectRatioDisplayFormat	                                 */
/*                                                                       */
/* Description:  Set the preferred aspect ratio and display format for HD group   */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   UBYTE aspect_ratio,UBYTE display_format                           */
/*************************************************************************/
STATUS ENGAPIHIDEFSetAspectRatioDisplayFormat(UBYTE aspect_ratio,UBYTE display_format);

/*************************************************************************/
/* Function:     ENGAPIHIDEFSetTransientAspectRatioDisplayFormat	                                 */
/*                                                                       */
/* Description:  Set the transient aspect ratio and display format for HD group   */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   UBYTE aspect_ratio,UBYTE display_format                           */
/*************************************************************************/
STATUS ENGAPIHIDEFSetTransientAspectRatioDisplayFormat(_in_ UBYTE aspect_ratio,_in_ UBYTE display_mode);


/*************************************************************************/
/* Function:     ENGAPIHIDEFGetTransientDisplayFormat                    */
/*                                                                       */
/* Description:  Get the transient display format for HD group   */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   UBYTE * display_format                         */
/*************************************************************************/

STATUS ENGAPIHIDEFGetTransientDisplayFormat(UBYTE * display_format);


/*************************************************************************/
/* Function:     ENGAPIHIDEFIsDeviceConnected			                 */
/*                                                                       */
/* Description:  Gets the current hot plug status of specified AV Port   */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:  _in_ UBYTE port, _out_ BOOLEAN *conected				 */
/*************************************************************************/
STATUS
	ENGAPIHIDEFIsDeviceConnected(_in_ UBYTE port, _out_ BOOLEAN *conected);


/*************************************************************************/
/* Function:     ENGAPIHIDEFGetSupportedResolution                       */
/*                                                                       */
/* Description:  Gets the supported resolution for the specified port    */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE port, _out_ VIDEO_MODE_EXT * video_mode_ext  */
/*************************************************************************/
STATUS
	ENGAPIHIDEFGetSupportedResolution(_in_ UBYTE port, _out_ VIDEO_MODE_EXT * video_mode_ext );

/*************************************************************************/
/* Function:     ENGAPIHIDEFGetCopyProtectionStatus                      */
/*                                                                       */
/* Description:  Gets the Copy Protection Status of specified port       */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   __in_ UBYTE port, _out_ UBYTE *cp_status				 */
/*************************************************************************/
STATUS
	ENGAPIHIDEFGetCopyProtectionStatus(_in_ UBYTE port, _out_ UBYTE *cp_status);

/*************************************************************************/
/* Function:     ENGAPIHIDEFGetAspectRatio                               */
/*                                                                       */
/* Description:  Gets the current Aspect Ratio for specified port        */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:  _in_ UBYTE port , _out_ UBYTE * aspect_ratio			 */
/*************************************************************************/
STATUS
	ENGAPIHIDEFGetAspectRatio(_in_ UBYTE port , _out_ UBYTE * aspect_ratio);

/*************************************************************************/
/* Function:     ENGAPIHIDEFGetNumAVPortVideoModes                       */
/*                                                                       */
/* Description:  Gets the num of Output video mode supported by AV Port  */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE jPort , _out_ USHORT * size					 */
/*************************************************************************/

STATUS
		ENGAPIHIDEFGetNumAVPortVideoModes(UBYTE jPort , USHORT * size);

/*************************************************************************/
/* Function:     HIDEF_SetHDControlPropertiesWithCore					 */
/*                                                                       */
/* Description:  Sets the HD Control Properties with Core                */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ PERSISTENT_HD_CONTROL *hd_control					 */
/*************************************************************************/
STATUS
	HIDEF_SetHDControlPropertiesWithCore(_in_ PERSISTENT_HD_CONTROL *hd_control);

/*************************************************************************/
/* Function:     HIDEF_SetHDPortPropertiesWithCore					 	 */
/*                                                                       */
/* Description:  Sets the HD port Properties with Core                   */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ PERSISTENT_HD_PORT *hd_port					 	 */
/*************************************************************************/
STATUS
	HIDEF_SetHDPortPropertiesWithCore(_in_ PERSISTENT_HD_PORT *hd_port);

/*************************************************************************/
/* Function:     HIDEF_UpdateHDMIHotplugStatus                           */
/*                                                                       */
/* Description:  Sets the HDMI Hotplug status                            */
/*                                                                       */
/* Returns:      NONE                                                    */
/*                                                                       */
/* Parameters:   _in_ BOOLEAN hotplug_stat                               */
/*************************************************************************/
void HIDEF_UpdateHDMIHotplugStatus(_in_ BOOLEAN hotplug_stat );

/*******************************************************************************
 *
 *  Function Name : HIDEF_SetConstrainImageSizePortWithCore
 *
 *  Description   : Sets the constrain image size properties with core
 *                  to constrain the image for the given port
 *
 *  Parameters    : void
 *
 *  Returns       : STATUS
 *                  if success returns status OK else ERROR
 ******************************************************************************/
STATUS
    HIDEF_SetConstrainImageSizePortWithCore(void);

/*************************************************************************/
/* Function:     ENGAPIHIDEFGetPortDiagnostics					 	     */
/*                                                                       */
/* Description:  Gets the port Diagnostics                               */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE port, _out_ AV_PORT_DIAGS * PortDiag	 	 */
/*************************************************************************/
STATUS
	ENGAPIHIDEFGetPortDiagnostics( _in_ UBYTE port, _out_ AV_PORT_DIAGS * PortDiag);
/*************************************************************************/
/* Function:     ENGAPIHIDEFGetPortStatus	     				 	     */
/*                                                                       */
/* Description:  Gets the port Diagnostics                               */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE active_port, _out_ BOOLEAN * enable  	 	 */
/*************************************************************************/
STATUS
	ENGAPIHIDEFGetPortStatus(_in_ UBYTE active_port, _out_ BOOLEAN * enable);

/*************************************************************************/
/* Function:     ENGAPIHIDEFGetAVPortEDID	     				 	     */
/*                                                                       */
/* Description:  Gets Extended Display Infomrmation Data of the AV Port  */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE port, _out_ UBYTE *edid_buffer       	 	 */
/*               _in_out_ USHORT *pBuffer_len                            */
/*************************************************************************/
STATUS
    ENGAPIHIDEFGetAVPortEDID(_in_ AV_OUTPUT_PORT port, _out_ UBYTE *edid_buffer, _in_out_ USHORT *pBuffer_len);

#endif /* FEATURE_HDSUPPORT */
#endif /* _HDTV_H_ */

