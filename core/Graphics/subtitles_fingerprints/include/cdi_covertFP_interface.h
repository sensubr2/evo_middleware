/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */

#ifndef CDI_COVERT_FP_INTERFACE_H
#define CDI_COVERT_FP_INTERFACE_H

typedef struct tag_CovertFPObject
{
    DavinciPlaneDimension dimension;
    DavinciRect inputWindow;
    DavinciRect outputWindow;
} CovertFPObject;

/*********************************************************************************************************************************
** Function Name : GuiCovertFPGetOSDInputDimension **
** Description : API to get current Graphics OSD Dimension
** Output Parameters : ** 1> *width - to be updated with OSD width
*                        2) *height - to be updated with OSD height**
** Returns : Returns ERR_DAVINCI_OK on success and appropriate DAVINCI ERR on failure **
*********************************************************************************************************************************/
STATUS GuiCovertFPGetOSDInputDimension (USHORT *width, USHORT *height);

/*********************************************************************************************************************************
** Function Name : GuiCovertFPCreateObject **
** Description : Create object to display FP data.
** Output Parameters : objectID - covertFP object ID on successfull creation
*  Input Parameters : covertFPData > FP input and output window for rendering
** Returns : Returns ERR_DAVINCI_OK on success and appropriate DAVINCI ERR on failure **
*********************************************************************************************************************************/
STATUS GuiCovertFPCreateObject (CovertFPObject *covertFPData, uint32_t *objectID);

/*********************************************************************************************************************************
** Function Name : GuiCovertFPSetVisibilty **
** Description : Hide or to show FP .
** Output Parameters : NONE
*  Input Parameters : objectID > FP objectId
                      visibility --> FP to be show/hide
** Returns : Returns ERR_DAVINCI_OK on success and appropriate DAVINCI ERR on failure **
*********************************************************************************************************************************/
STATUS GuiCovertFPSetVisibilty(uint32_t objectID, BOOLEAN visibility);

/*********************************************************************************************************************************
** Function Name : GuiCovertFPDestroyObject **
** Description : To destroy valid FP object.
** Output Parameters : NONE
*  Input Parameters : objectID > FP objectId
** Returns : Returns ERR_DAVINCI_OK on success and appropriate DAVINCI ERR on failure **
*********************************************************************************************************************************/
STATUS GuiCovertFPDestroyObject(uint32_t objectID);

/*********************************************************************************************************************************
** Function Name : GuiCovertFPCopyData **
** Description : Copy input FP data to FP plane to Display.
** Output Parameters : NONE
*  Input Parameters : objectID > FP objectId
                      src --> FP to be copied to FP plane
** Returns : Returns ERR_DAVINCI_OK on success and appropriate DAVINCI ERR on failure **
*********************************************************************************************************************************/
STATUS GuiCovertFPCopyData(uint32_t objectID, DavinciBlitParam *src);

#endif

