/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :        Phase One API
*  Task/Module Name    :        GUI
*  File Name           :
*  Author              :        Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   TAYLORST  $$Date:   Sep 19 2001 15:32:18  $
*
******************************************************************************/
#ifndef APISCRMN_H
#define APISCRMN_H

/*! \file apiscrmn.h
 *  \brief API for Screen Manager module
 *
 *  Provides interfaces for the Screen Manager APIs.
 */
 
/*! \ingroup apiscrmn_status_values
 * @{
 */
 
#define FAIL                1      /*!< Return status for failure */
#define ILLEGAL_AREA_TAG    2      /*!< Area tag does not exist return status */
#define AREA_NOT_AVAILABLE  3      /*!< Return status for  area already in use by higher priority task */
#define ILLEGAL_COORDINATES 4      /*!< Return status for area info containing illegal coordinates*/
#define NO_SLOTS_AVAILABLE  5      /*!< Return status for slots not available */
#define SCREEN_AREA_CLASH   6      /*!< Return status incase of creating screen area for existing area */
#define OUT_OF_MEM          7      /*!< Return status for HDI routine unable to create area */
/*! @}  */

/*! \ingroup apiscrmn_enums
 * @{
 */

/*! \brief This enumerated type lists the hidden and visible states of an OSD area. */
enum AREA_STATUS
{
	AS_HIDDEN,
	AS_ON_SCREEN
};

/*! \brief Type of Tag Area */
typedef enum tagAreaType
{
    OSD_AREA,
    OFFSCREEN_AREA
} AREA_TYPE;
/*! @}  */

/*! \ingroup apiscrmn_functions
 * @{
 */

/*******************************************************************************
 *
 *  Function Name : APIRequestOSDArea
 *
 *******************************************************************************/
/*!
 *  \brief                  This function creates an OSD area on the visible OSD page
 *
 *  \param[in]              *area        Pointer to the area creation data.
 *  \param[out]             *area_tag    Pointer to the tag of the created area.
 *
 *  \return                 STATUS       OK                  - Successful,
 *                                       FAIL                - Failure,
 *                                       ILLEGAL_COORDINATES - Area info contains
 *                                                             illegal coordinates,
 *                                       SCREEN_AREA_CLASH   - Existing area prevents
 *                                                             creation,
 *                                       OUT_OF_MEM          - HDI routine unable to
 *                                                             create area
 *  \sa                     apiscrmn_status_values
 *
  *******************************************************************************/
STATUS APIRequestOSDArea(const OSDAREA *area, TAG *area_tag);
/*******************************************************************************
 *
 *  Function Name : APIGetAreaStatus
 *
 *******************************************************************************/
/*!
 *  \brief                  This function retrieves the current state (either
 *                          hidden or visible) of an OSD area.
 *
 *  \param[in]              area_tag     Tag of the area whose state is required.
 *  \param[out]             *status      Pointer to the area status.
 *
 *  \return                 STATUS       OK               - Successful,
 *                                       ILLEGAL_AREA_TAG - Area tag does not exist
 *  \sa                     apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIGetAreaStatus (TAG area_tag, enum AREA_STATUS *status);
/*******************************************************************************
 *
 *  Function Name : APIGetAreaPos
 *
 *******************************************************************************/
/*!
 *  \brief                  This function retrieves the position and size
 *                          of an OSD area. 
 *
 *  \param[in]             area_tag      Tag of the area whose position
 *                                       and size is required.
 *  \param[out]            *x_start      Pointer to the horizontal position
 *                                       (in pixels) of the top left corner of the 
 *                                       area relative to the active screen area.
 *  \param[out]            *y_start      Pointer to the vertical position (in lines)
 *                                       of the top left corner of the area relative
 *                                       to the active screen area.
 *  \param[out]            *width        Pointer to the width (in pixels) of the area.
 *  \param[out]            *height       Pointer to the height (in lines) of the area.
 *
 *  \return                STATUS        OK               - Successful,
 *                                       ILLEGAL_AREA_TAG - Area tag does not exist
 *  \sa                    apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIGetAreaPos(TAG area_tag, USHORT *x_start, USHORT *y_start, USHORT *width, USHORT *height);
/*******************************************************************************
 *
 *  Function Name : APIShowArea
 *
 *******************************************************************************/
/*!
 *  \brief                  This function shows or hides an OSD area on the 
 *                          visible OSD page.
 *
 *  \param[in]              area_tag     Tag of the area to be shown or hidden.
 *  \param[in]              show         TRUE to show the area,
 *                                       FALSE to hide the area.
 *
 *  \return                 STATUS       OK               - Successful,
 *                                       ILLEGAL_AREA_TAG - Area tag does not exist,
 *                                       FAIL             - Failure
 *  \sa                     apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIShowArea(TAG area_tag, BOOLEAN show);
/*******************************************************************************
 *
 *  Function Name : APIFreeOSDArea
 *
 *******************************************************************************/
/*!
 *  \brief                  This function deletes an OSD area on the visible or
 *                          off-screen OSD page
 *
 *  \param[in]              tag          Tag of the area to be deleted.
 *
 *  \return                 STATUS       OK               - Successful,
 *                                       ILLEGAL_AREA_TAG - Area tag does not exist
 *  \sa                     apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIFreeOSDArea(TAG tag);
/*******************************************************************************
 *
 *  Function Name : APIMoveOSDArea
 *
 *******************************************************************************/
/*!
 *  \brief                  This function moves an OSD area
 *
 *  \param[in]              area_tag     Tag of the area to be moved.
 *  \param[in]              new_x        The new horizontal position (in pixels)
 *                                       of the top left cornerof the are relative
 *                                       to the active screen area.
 *  \param[in]              new_y        The new vertical position (in lines) of
 *                                       the top left corner ofthe area relative
 *                                       to the active screen area.
 *
 *  \return                 STATUS       OK                  - Successful,
 *                                       ILLEGAL_AREA_TAG    - Area tag does not
 *                                                             exist,
 *                                       FAIL                - Failure,
 *                                       ILLEGAL_COORDINATES - Area info contains
 *                                                             illegal coordinates,
 *                                       AREA_NOT_AVAILABLE  - Area already in use 
 *                                                             by higher priority 
 *                                                             task
 *  \sa                     apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y);

/* Offscreen area support */
/*******************************************************************************
 *
 *  Function Name : APIRequestOffscreenArea
 *
 *******************************************************************************/
/*!
 *  \brief                  This function creates an OSD area on the off-screen
 *                          OSD page. 
 *
 *  \param[in]              *area        Pointer to the area creation data.
 *  \param[out]             *area_tag    Pointer to the tag of the created area.
 *
 *  \return                 STATUS       OK                  - Successful,
 *                                       FAIL                - Failure,
 *                                       ILLEGAL_COORDINATES - Area info contains
 *                                                             illegal coordinates,
 *                                       SCREEN_AREA_CLASH   - Existing area 
 *                                                             prevents creation,
 *                                       OUT_OF_MEM          - HDI routine unable
 *                                                             to create area
 *  \sa                     apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIRequestOffscreenArea(const OSDAREA *area, TAG *area_tag);
/*******************************************************************************
 *
 *  Function Name : APIGetFreeOffscreenPosition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function reserves a region of a specified size
 *                          in an off-screen OSD area.
 *
 *  \param[in]              offscreen_area   Tag of the area in which the
 *                                           region is to be reserved.
 *  \param[in]              width            Width (in pixels) of the region
 *                                           to reserve.
 *  \param[in]              height           Height (in lines) of the region
 *                                           to reserve.
 *  \param[out]             *x               Pointer to the x-coordinate 
 *                                           (in pixels, relative to the
 *                                           OSD area)of the top left corner
 *                                           or the reserved region.
 *  \param[out]             *y               Pointer to the y-coordinate(in lines
 *                                           ,relative to the OSD area)of the top
 *                                           left corner of the reserved region.
 *
 *  \return                 STATUS           OK                  - Successful,
 *                                           ILLEGAL_AREA_TAG    - Area tag does
 *                                                                 not exist,
 *                                           FAIL                - Failure
 *  \sa                     apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIGetFreeOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT *x, USHORT *y);
/*******************************************************************************
 *
 *  Function Name : APIReleaseOffscreenPosition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function releases a previously reserved region
 *                          of a specified size at a specified location in an 
 *                          off-screen OSD area.
 *                          
 *
 *  \param[in]              offscreen_area      Tag of the area in which the
 *                                              region is to be released.
 *  \param[in]              width               Width (in pixels) of the region
 *                                              to release.
 *  \param[in]              height              Height (in lines) of the region
 *                                              to release.
 *  \param[in]              x                   x-coordinate (in pixels, relative
 *                                              to the OSD area) of the top left 
 *                                              corner or the region to release.
 *  \param[in]              y                   y-coordinate (in lines, relative
 *                                              to the OSD area) of the top left
 *                                              corner of the region to release.
 *
 *  \return                 STATUS              OK               - Successful,
 *                                              ILLEGAL_AREA_TAG - Area tag
 *                                                                 does not exist,
 *                                              FAIL             - Failure
 *  \sa                     apiscrmn_status_values
 *
 *******************************************************************************/
STATUS APIReleaseOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT x, USHORT y);
/*! @}  */

#endif
