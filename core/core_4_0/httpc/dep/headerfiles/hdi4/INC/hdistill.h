/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdistill.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   BERRYW  $$Date:   Oct 04 2001 10:47:12  $
*
******************************************************************************/

#ifndef _HDISTILL_H
#define _HDISTILL_H

typedef enum still_plane_pages
{
	STILL_PAGE_0  = 0
} STILL_PLANE_PAGES;


/* still plane specific HDI_STATUS return values (0-15 reserved) */

#define DECODE_IN_PROGRESS     16
#define LOAD_REQUEST_OVERFLOW  17
#define FRAME_BUFFER_OVERFLOW  18
#define LOAD_IN_PROGRESS       19
#define STILL_DATA_ERROR       20
#define VIDEO_ACTIVE           21


extern HDI_STATUS HDIEnableStillPlaneXt (DEVICE_NO decoder,
									   BOOLEAN still_plane_enabled);

extern HDI_STATUS HDIResetIFrameLoadXt (DEVICE_NO decoder);

extern HDI_STATUS HDIRequestIFrameLoadXt (DEVICE_NO decoder,
										UBYTE  *buffer_p,
                                        USHORT num_bytes,
                                        TAG    request_tag,
                                        UBYTE  event_qualifier);

extern HDI_STATUS HDIDecodeToStillXt (DEVICE_NO decoder,
									STILL_PLANE_PAGES page_id,
                                    USHORT  x_offset,
                                    USHORT  y_offset);

extern HDI_STATUS HDIDecodeToVideoXt (DEVICE_NO decoder);

extern HDI_STATUS HDISetStillWindowXt (DEVICE_NO decoder,
									 USHORT x_start,
                                     USHORT y_start,
                                     USHORT width,
                                     USHORT height);

extern HDI_STATUS HDIEnableStillWindowXt (DEVICE_NO decoder, 
										BOOLEAN still_window_enabled);

extern HDI_STATUS HDISetStillPlaneTilingXt (DEVICE_NO decoder,
										  STILL_PLANE_PAGES page_id,
                                          USHORT  width,
                                          USHORT  height);

extern HDI_STATUS HDIClearStillPlaneXt (DEVICE_NO decoder,
									  STILL_PLANE_PAGES page_id,
                                      USHORT  x_start,
                                      USHORT  y_start,
                                      USHORT  width,
                                      USHORT  height,
                                      YUV_COLOUR *colour_p);

extern HDI_STATUS HDICopyIFrameBlockXt (DEVICE_NO decoder,
									  STILL_PLANE_PAGES src_page_id,
                                      STILL_PLANE_PAGES dest_page_id,
                                      USHORT  src_x,
                                      USHORT  src_y,
                                      USHORT  width,
                                      USHORT  height,
                                      USHORT  dest_x,
                                      USHORT  dest_y);

extern HDI_STATUS HDISetStillPlaneFadeXt (DEVICE_NO decoder,
										UBYTE still_transparency);


#endif /* #ifndef _HDISTILL_H */

