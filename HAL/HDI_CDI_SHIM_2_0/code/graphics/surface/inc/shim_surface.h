/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_surface.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for Surface device component definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface CI_506
*/
#ifndef SHIM_SURFACE_H
#define SHIM_SURFACE_H

/*Device State model*/
/* SURFACE_STATE defines the surface device sates */
typedef enum
{
   SURFACE_CLOSED,
   SURFACE_OPENED,
   SURFACE_CONFIGURED,
   SURFACE_MAPED
}SURFACE_STATE;


/* Surface Device DataStructure*/

typedef struct SHIM_SURFACE_s
{
    int                                     fd;                                              /* surface device opened file descriptor */
    char                                  name[NDS_MAX_DEV_LENGTH];   /* surface device name */
    SurfaceCapsEx                   caps;                                          /* surface device capabilities */
    SURFACE_STATE                surface_state;                           /* state of Surface device */
    uint32_t                             functionalityMask;                    /*Feature mask*/
    uint8_t                               numofsourceconnections;        /*Number of sources that can be connected to this surface*/
    char                               **sourcenames;                       /*Source names*/
    OS_EVENT                         *surface_sem;                           /* pointer to semaphore for sync */
    SurfaceWindowAlignment    alignment;                                 /* Alignment requirements of I/O windows */
    SurfaceConfiguration          config;                                       /* Surface configuration includes pixel format and dimensions*/
    VoSurfaceType                   type;                                         /* Type of surface like Video,OSD and Graphichs */
    int8_t                                currentsource;                         /*current chosen source*/
    int                                     index;                                       /* user identifier -REVISIT for necessity MSRAM*/
    int                                     viewport[MAX_NUM_VIEWPORT];  /* viewports which can be attched to the surface*/
    int                                     num_viewport;                          /* Maximum Number of viewports allowed */ 

    int                                     attachedViewport[MAX_NUM_VIEWPORT];  /* to identify viewports which are attached to the surface currently  */
    int                                     num_attachedViewport;                          /* to identify number of attached viewports to the surface currently */ 
    
    int                                     swapAttachedViewport[MAX_NUM_VIEWPORT];  /* viewports are stored from other surface during swap Video, after swap these viewports are updated to attachedViewport */
    int                                     num_swapAttachedViewport;                          /* number of viewports from other surface counted during swap Video, after swap it will be reset to zero */
    
    //bool 					isAttachedToVideoDecoder;      /* this is used to retrieve the surface which is not attached to the video decoder */

}SHIM_SURFACE_t;

/* Surface Function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS SHIM_SURFACE_Init(void);
HDI_STATUS SHIM_SURFACE_Setup(void);
HDI_STATUS SHIM_SURFACE_DeInit(void);
HDI_STATUS SHIM_SURFACE_Device_Close(int surface_no);

HDI_STATUS VoSurfaceGetSurfaceNumber( VoSurfaceType surfaceType,uint8_t Index,uint8_t *pSurfaceNumber);
HDI_STATUS VoSurfaceGetInfo( uint8_t surfaceNumber, uint32_t *pPixelFormats, uint32_t *pClutFormats,Dimension *pMaxDimension,bool *pReadWrite);
HDI_STATUS VoSurfaceSetConfig( uint8_t surfaceNumber,SurfaceConfiguration *pSurfaceConfig);
HDI_STATUS VoSurfaceAttachDecoder( uint8_t surfaceNumber, DeviceName *pDecoderDevice);
HDI_STATUS VoSurfaceGetWindowAlignment(int surfaceNum);
HDI_STATUS VoSurfaceGetfd(uint8_t surfaceno, uint8_t *fd);

HDI_STATUS VoGetViewPortIds( int *viewport, int surface, int *numviewports);
HDI_STATUS VoGetViewportIdToAttachSurface(int decoder, int blender, int *viewportId);
HDI_STATUS VoGetAttachedViewportIdFromSurface(int decoder, int blender, int *viewportId);
HDI_STATUS VoGetAttachedViewportIdToSwap(int decoder, int blender,int surface, int *viewportId, int *viewportIndex);

HDI_STATUS VoGetViewportIdWithPrimaryStatus(int decoder, int blender, int *viewportId);

#endif /*SHIM_SURFACE_H */


