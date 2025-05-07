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
*  Project Name        : InteractiveHeader
*  Task/Module Name    : DaVinci Graphics Library API Header
*  File Name           : apigfxex.h
*  Author              : Isha Dave
*  Originated          : Isha Dave
*
******************************************************************************/


#ifndef __APIGFXEX_H__
#define __APIGFXEX_H__

/* Structure: IFrameData
 ******************************************************************************/
 /*
 *
  * \brief      .        This structure contains the data about HD or SD IFrame
  *
  * \param[in]  .        data              -  This is pointer to the IFrame data
  *                      numBytes          -  Contains number of bytes of IFrame
  *                      width             -  Width of the IFrame
  *                      height            -  Height of the IFrame
  *
 ******************************************************************************/
typedef struct {
    UBYTE *data;
    ULONG numBytes;
    USHORT width;
    USHORT height;
}IFrameData;

/* Function: APIDrawDataToStillPlaneAndCache
 ******************************************************************************/
 /*
 *
 * \brief      .        This routine allows the application draw an I Frame onto
 *                      the Still Plane. The I Frame data is passed in directly as a
 *                      parameter.
 *
 * \param[in]  .        num_bytes       - number of bytes of I Frame data
 *
 * \param[in]  .        x               - top left x-coord of area to be drawn
 *
 * \param[in]  .        y               - top left y-coord of area to be drawn
 *                                        event_qualifier - uniquely identifies the call
 * \param[in]  .        i_frame         - I Frame data
 *
 * \param[in]  .        resourceid         - Unique ID for the resourcepool resource
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *
 ******************************************************************************/
STATUS APIDrawDataToStillPlaneAndCache(UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier, ULONG resourceid);

#if defined CDI_IMPLEMENTATION
/* ******************************************************************************
 * \Function     .      APIDecodeAndBlitIFrameOnSurface
 *
 * \brief        .      This routine allows to display an IFrame at the boot up
 *                      which helps user to know the status of the STB. This API
 *                      is called from the Main function residing in Coremain.c
 *                      after the initialization of Graphics Devices and SHIM
 *                      initialization(initialization of AV devices).
 *                      Also this routine expects the correct population of the
 *                      IFrameData structure which contains sensitive parameters 
 *                      such as pointer to the image data, number of the bytes 
 *                      for the image, width and height of the image. The width 
 *                      and height of the image has to be in accordance with the 
 *                      resolution of the IFrame surface. Example: For SD image, 
 *                      size has to be 720 X 576 and for HD image, image size 
 *                      has to be 1280 X 720 only.
 *                      The image size and parameters other than the mentioned 
 *                      above will give unexpected results.
 *                      
 * \PreRequisite .      Graphics HD/SD surface/viewport and iframe surface and 
 *                      decoder should be up before invoking this API. 
 *
 * \param[in]    .      i_frame           - I Frame Data (data, numBytes, 
 *                                          width and height)
 *
 * \return       .      status
 *                      OK                - success
 *                      ERROR             - failure
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *
 * \NOTE         .      This feature is not tested with Android Framework.
 *
 ******************************************************************************/
STATUS APIDecodeAndBlitIFrameOnSurface(IFrameData i_frame, uint32_t resolution);
#endif  //CDI_IMPLEMENTATION

#endif
