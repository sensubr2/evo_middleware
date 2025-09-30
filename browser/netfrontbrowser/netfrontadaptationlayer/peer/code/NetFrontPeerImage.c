#if 1
/*
    slim_decoder_bmp.c
    Copyright(c) 1996-2006 ACCESS CO., LTD.
    All rights are reserved by ACCESS CO., LTD., whether the whole or
    part of the source code including any modifications.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       NetFrontPeerImage.c
 * \brief      TBD
 *
 * \copydoc    PeerImage
 * \addtogroup PeerImage
 * \ingroup    Peer
 *
 * \brief      TBD
 *
 *
 *    TBD
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
//#include "davinci2d.h"
#include "davinciapi.h"
#include "api_dvci.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "netfunctdec.h"


#include "NetFrontP.h"
#include "wv_peer_image.h"

static DavinciCanvas   *canvas     =   NULL;

/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_init()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
wv_peer_image_init()
{


#if 0
   NetFrontContext*     netfront;

   NETFRONT_TRACE_ENTER("wv_peer_image_init", NETFRONT_TRACE_LOW, (NULL));

   netfront = (NetFrontContext*)s_netfront;

   if(netfront->graphic_context.yaim_client_id == 0)
   {
      netfront->graphic_context.yaim_client_id = MhwYaimOpenSession();
      NETFRONT_TRACE(NETFRONT_TRACE_LOW, ("open Yaim session, id : %d", netfront->graphic_context.yaim_client_id));
   }
   else
   {
      NETFRONT_TRACE(NETFRONT_TRACE_LOW, ("Yaim session already open, id : %d", netfront->graphic_context.yaim_client_id));
   }

    NETFRONT_TRACE_EXIT("wv_peer_image_init", NETFRONT_TRACE_LOW, (NULL));
    return;
#endif
}

/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_term()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
wv_peer_image_term()
{


#ifdef TEMP
       NETFRONT_TRACE_ENTER("wv_peer_image_term", NETFRONT_TRACE_LOW, (NULL));

       NETFRONT_TRACE_EXIT("wv_peer_image_term", NETFRONT_TRACE_LOW, (NULL));
#endif //TEMP

    return;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_create()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   aNetFrontPixelFormat
 *                    description for this param
 * \param[in,out]   aClut
 *                    description for this param
 * \param[in,out]   aClutFormat
 *                    description for this param
 * \param[in,out]   aNbColor
 *                    description for this param
 * \param[in,out]   aClutMatcher
 *                    description for this param
 * \param[in,out]   anImage
 *                    description for this param
 *
 * \return    Nothing
 *
 * \retval   SLIM_POLL_ERROR
 *             description
 * \retval   SLIM_POLL_SLEEP
 *             description
 * \retval   SLIM_POLL_CONTINUE
 *             description
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int
wv_peer_image_create(slim_int  aNetFrontPixelFormat, slim_byte *  aClut, slim_int  aClutFormat, slim_word  aNbColor,
                     slim_opaque aClutMatcher, slim_opaque* anImage)

{


#ifdef TEMP
      Int32 yaimCreateStatus = 0;
       NetFrontContext*     netfront;

       NETFRONT_TRACE_ENTER("wv_peer_image_create", NETFRONT_TRACE_MEDIUM, ("pixel format: %d, image: %d", aNetFrontPixelFormat, (Int32)anImage));

       netfront = (NetFrontContext*)s_netfront;

            yaimCreateStatus = MhwYaimCreate(netfront->graphic_context.yaim_client_id,
                MHW_YAIM_RGB_RGBA16_4444,     /*    MhwYaimColorMode        */
                (Card8 *)aClut,                 /*  Card8                   */
                TRUE,                           /*  Bool                    */
                (MhwYaimLayer) 0x2,             /* layer graphique          */
                NULL,                   /*  void                    */
                NULL,                           /*  MhwYaimCallback         */
                NULL,                           /*  MhwYaimClientCallback   */
                MhwSchThreadGetCurrentThread(), /*  MhwSchThread            */
                (MhwYaimHandle *)anImage);      /*  MhwYaimHandle           */


            if (yaimCreateStatus != ERR_NONE)
            {
                NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_create()::    could not create image because  yaimCreateStatus    == %d", yaimCreateStatus));
                NETFRONT_TRACE_EXIT("wv_peer_image_create", NETFRONT_TRACE_MEDIUM, (NULL));
                return SLIM_POLL_ERROR;
            }
            NETFRONT_TRACE_EXIT("wv_peer_image_create", NETFRONT_TRACE_MEDIUM, ("-> image: %d", (Int32)anImage));
#endif //TEMP

        return 0;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_destroy()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void wv_peer_image_destroy(slim_opaque anImage)
{

     if(canvas!=NULL)
     {
        APIDavinci_ReleaseSurfaceMemory(canvas);
        APIDavinci_DestroyCanvas(&canvas);
     }

#ifdef TEMP
        Int32 yaimDeleteStatus = 0;
        /* we are going to delete every images belonging to one same group => MHW_YAIM_ALL_IMAGES shall be used as an index*/
       NETFRONT_TRACE_ENTER("wv_peer_image_destroy", NETFRONT_TRACE_MEDIUM, ("image: %d", (Int32)anImage));

        yaimDeleteStatus = MhwYaimDelete((MhwYaimHandle)anImage, MHW_YAIM_ALL_IMAGES);
        if (yaimDeleteStatus != ERR_NONE)
        {
            NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_destroy()::   could not delete because yaimDeleteStatus == %d", yaimDeleteStatus));
        }

        NETFRONT_TRACE_EXIT("wv_peer_image_destroy", NETFRONT_TRACE_MEDIUM, ("-> %d", (Int32)anImage));
#endif //TEMP

    return;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_add_data()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 * \param[in,out]   anAddress
 *                    description for this param
 * \param[in,out]   aLength
 *                    description for this param
 *
 * \return    TBD
 *
 * \retval   SLIM_POLL_ERROR
 *             description
 * \retval   SLIM_POLL_SLEEP
 *             description
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int
wv_peer_image_add_data(slim_opaque anImage, slim_byte *anAddress, slim_word aLength)
{
        STATUS status = ERROR;



         status = APIDavinci_CreateCanvasFromImageData((UBYTE *)"DYNAMIC_MEMORY", (UBYTE*)anAddress, aLength, &canvas);
#ifdef TEMP
        Int32 yaimAddDataStatus=0;

       NETFRONT_TRACE_ENTER("wv_peer_image_add_data", NETFRONT_TRACE_MEDIUM, ("image: %d, adr: %d, lg: %d", (Int32)anImage, (Int32)anAddress, aLength));

        yaimAddDataStatus = MhwYaimAddData ((MhwYaimHandle) anImage, (Card8 *) anAddress, (Card32) aLength);

        if (yaimAddDataStatus !=0)
        {
            NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_add_data()::  could not add data because yaimAddDataStatus == %d", yaimAddDataStatus));
            NETFRONT_TRACE_EXIT("wv_peer_image_add_data", NETFRONT_TRACE_MEDIUM, (NULL));
            return SLIM_POLL_ERROR;
        }
        else
        {
            NETFRONT_TRACE_EXIT("wv_peer_image_add_data", NETFRONT_TRACE_MEDIUM, ("ok"));
            return SLIM_POLL_SLEEP;

    }
        #endif //TEMP
        //return 0;
        if(status == OK)
        {
            return SLIM_POLL_SLEEP;
        }
        else
        {
            return SLIM_POLL_ERROR;
        }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_resume()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 *
 * \return    TBD
 *
 * \retval   SLIM_POLL_ERROR
 *             description
 * \retval   SLIM_POLL_SLEEP
 *             description
 * \retval   SLIM_POLL_CONTINUE
 *             description
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int
wv_peer_image_resume(slim_opaque anImage)
{


#ifdef TEMP
        Int32 yaimResumeStatus=0;
        Int32 yaimDecompStatus=0;

       NETFRONT_TRACE_ENTER("wv_peer_image_resume", NETFRONT_TRACE_MEDIUM, ("image: %d", (Int32)anImage));

        yaimResumeStatus = MhwYaimResumeSynchronous((MhwYaimHandle)anImage);

        yaimDecompStatus = MhwYaimGetDecompStatus();
        switch (yaimDecompStatus)
        {
            case MHW_YAIM_NEW_IMAGE:
                NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_resume()::    could not resume image synch properly because   yaimDecompStatus == %d", yaimDecompStatus));
                NETFRONT_TRACE_EXIT("wv_peer_image_resume", NETFRONT_TRACE_MEDIUM, ("MHW_YAIM_NEW_IMAGE"));
                return SLIM_POLL_ERROR;

            case MHW_YAIM_DECOMP_ERROR:
            case MHW_YAIM_DECOMP_FATAL_ERROR:
                NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_resume()::    could not resume image synch properly because   yaimDecompStatus == %d", yaimDecompStatus));
                NETFRONT_TRACE_EXIT("wv_peer_image_resume", NETFRONT_TRACE_MEDIUM, ("MHW_YAIM_DECOMP_ERROR, MHW_YAIM_DECOMP_FATAL_ERROR"));
                return SLIM_POLL_ERROR;

            case MHW_YAIM_DECOMP_NEW_DATA :
                NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_resume()::    should never occur, internal decomp state   => yaimDecompStatus == %d", yaimDecompStatus));
                NETFRONT_TRACE_EXIT("wv_peer_image_resume", NETFRONT_TRACE_MEDIUM, ("MHW_YAIM_DECOMP_NEW_DATA"));
                return SLIM_POLL_ERROR;

            case MHW_YAIM_DECOMP_END:
                NETFRONT_TRACE_EXIT("wv_peer_image_resume", NETFRONT_TRACE_MEDIUM, ("MHW_YAIM_DECOMP_END"));
                return SLIM_POLL_SLEEP;

            case MHW_YAIM_DECOMP_WAITING_FOR_DATA:
                NETFRONT_TRACE_EXIT("wv_peer_image_resume", NETFRONT_TRACE_MEDIUM, ("MHW_YAIM_DECOMP_WAITING_FOR_DATA"));
                return SLIM_POLL_CONTINUE;

            default:
                NETFRONT_TRACE_EXIT("wv_peer_image_resume", NETFRONT_TRACE_MEDIUM, ("default status"));
                return SLIM_POLL_ERROR;
    }


#endif //TEMP
        return SLIM_POLL_SLEEP;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_getAnimationDescription()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 * \param[in,out]   aNbLoops
 *                    description for this param
 * \param[in,out]   aNbElements
 *                    description for this param
 * \param[in,out]   dltime
 *                    description for this param
 *
 * \return    TBD
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int
wv_peer_image_getAnimationDescription(slim_opaque anImage, slim_int* aNbLoops, slim_half* aNbElements)

{



#ifdef TEMP
       Int32 yaimGetAnimDescStatus = 0;
       MhwYaimAnimationDesc* yaimGetAnimDesc = NULL;

       NETFRONT_TRACE_ENTER("wv_peer_image_getAnimationDescription", NETFRONT_TRACE_MEDIUM, ("image: %d", (Int32)anImage));
       yaimGetAnimDescStatus = MhwYaimGetAnimationDescription  ((MhwYaimHandle)anImage, aNbLoops, aNbElements, &yaimGetAnimDesc);

       if (yaimGetAnimDescStatus  != ERR_NONE)
       {
          NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_getAnimationDescription()::        could not get animation description because yaimGetAnimDescStatus == %d", yaimGetAnimDescStatus));
          NETFRONT_TRACE_EXIT("wv_peer_image_getAnimationDescription", NETFRONT_TRACE_MEDIUM, (NULL));
          return SLIM_POLL_ERROR;
       }

       NETFRONT_TRACE_EXIT("wv_peer_image_getAnimationDescription", NETFRONT_TRACE_MEDIUM, ("nbloop: %d, nbelm: %d, dltime: %d",*aNbLoops, *aNbElements, yaimGetAnimDesc->delay));

#endif //TEMP
   return 0;
}



slim_int wv_peer_image_getFrameDelayTime(slim_opaque anImage, slim_int frameNumber)

{


#ifdef TEMP
       Int32 yaimGetAnimDescStatus = 0;
       MhwYaimAnimationDesc* yaimGetAnimDesc = NULL;
       Int32 nbLoops;
       Int16 nbElt;
       yaimGetAnimDescStatus = MhwYaimGetAnimationDescription((MhwYaimHandle)anImage, &nbLoops, &nbElt, &yaimGetAnimDesc);
    /*  status = GFX_IMAGE_GetAnimationDescription((GFX_IMAGE_Image)anImage, &nbLoops, &getDl,  &nbElt );  */

       if (yaimGetAnimDescStatus  != ERR_NONE)
       {
          NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_getFrameDelayTime()::         could not get animation description because yaimGetAnimDescStatus == %d", yaimGetAnimDescStatus));
          NETFRONT_TRACE_EXIT("wv_peer_image_getFrameDelayTime", NETFRONT_TRACE_MEDIUM, (NULL));
          return SLIM_POLL_ERROR;
       }


     return yaimGetAnimDesc[frameNumber].delay*10;
#endif //TEMP
return 0;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_getImageCoordinates()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 * \param[in,out]   anIndex
 *                    description for this param
 * \param[in,out]   aX
 *                    description for this param
 * \param[in,out]   aY
 *                    description for this param
 * \param[in,out]   aWidth
 *                    description for this param
 * \param[in,out]   aHeight
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
wv_peer_image_getImageCoordinates(slim_opaque anImage, slim_half anIndex, slim_short *aX, slim_short *aY, slim_half *aWidth, slim_half *aHeight)
{
     *aX = 0;
     *aY = 0;
     *aWidth =0;
     *aHeight= 0;
#ifdef T
        Int32 yaimGetImgCoordStatus = 0;

       NETFRONT_TRACE_ENTER("wv_peer_image_getImageCoordinates", NETFRONT_TRACE_MEDIUM, ("image: %d, %d", (Int32)anImage, anIndex));

        yaimGetImgCoordStatus = MhwYaimGetImageCoordinates  ((MhwYaimHandle)anImage,  (Card8)anIndex, aX, aY, aWidth, aHeight);
        if (yaimGetImgCoordStatus != ERR_NONE)
        {
            NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_getImageCoordinates()::   could not get coordinates beacause  yaimGetImgTranspFlagStatus  == %d", yaimGetImgCoordStatus));
        }

        NETFRONT_TRACE_EXIT("wv_peer_image_getImageCoordinates", NETFRONT_TRACE_MEDIUM, ("-> %d, %d, %d, %d, %d", (Int32)anImage, *aX, *aY, *aWidth, *aHeight));
    return;

#endif //T
}


/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_getBackgroundColor()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 * \param[in,out]   anIndex
 *                    description for this param
 * \param[in,out]   aTransparentFlag
 *                    description for this param
 * \param[in,out]   aBackgroundColor
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
wv_peer_image_getBackgroundColor(slim_opaque anImage, slim_half anIndex, slim_bool *aTransparentFlag, slim_word *aBackgroundColor)
{

    *aBackgroundColor = 0x000000ff;
    *aTransparentFlag = FALSE;
#ifdef T
        Int32 backgndColorMode = 0;

        NETFRONT_TRACE_ENTER("wv_peer_image_getBackgroundColor", NETFRONT_TRACE_MEDIUM, ("image: %d, %d", (Int32)anImage, anIndex));

        backgndColorMode = MhwYaimGetBackgroundColor    ((MhwYaimHandle)anImage, MHW_YAIM_PICTURE, (Card8)anIndex, (Card8 *) aTransparentFlag);
        *aBackgroundColor = (slim_word) backgndColorMode;

        NETFRONT_TRACE_EXIT("wv_peer_image_getBackgroundColor", NETFRONT_TRACE_MEDIUM, ("-> trans: %d, bgc: %d", *aTransparentFlag, *aBackgroundColor));

#endif //T
    return;
}



/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_isImageOpaque()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 * \param[in,out]   anIndex
 *                    description for this param
 * \param[in,out]   aIsOpaque
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
wv_peer_image_isImageOpaque(slim_opaque anImage, slim_half anIndex, slim_bool *aIsOpaque)
{
*aIsOpaque = TRUE;

#ifdef T
        Int32 yaimGetImgTranspFlagStatus = 0;

        NETFRONT_TRACE_ENTER("wv_peer_image_isImageOpaque", NETFRONT_TRACE_MEDIUM, ("image: %d, %d", (Int32)anImage, anIndex));

        yaimGetImgTranspFlagStatus = MhwYaimGetImageTransparenceFlag ((MhwYaimHandle)anImage,
                                                                    (Card8)anIndex,  (Card8*)aIsOpaque);
       *aIsOpaque = !(*aIsOpaque);
        if (yaimGetImgTranspFlagStatus != ERR_NONE)
        {
            NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_term()::  could not get transparency flag beacause    yaimGetImgTranspFlagStatus  == %d", yaimGetImgTranspFlagStatus));
        }

        NETFRONT_TRACE_EXIT("wv_peer_image_isImageOpaque", NETFRONT_TRACE_MEDIUM, ("-> %d", *aIsOpaque));

#endif //T
    return;
}


//extern MhwYaimGroupDesc* YaimGroupGetGroupFromHandle     (MhwYaimHandle aHandle);


/******************************************************************************\
\******************************************************************************/
/*
 *  wv_peer_image_getData()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in,out]   anImage
 *                    description for this param
 * \param[in,out]   anIndex
 *                    description for this param
 * \param[in,out]   aData
 *                    description for this param
 * \param[in,out]   aNbBytesPerLine
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
slim_int
wv_peer_image_getData(slim_opaque anImage, slim_half anIndex, slim_byte **aData, slim_word *aNbBytesPerLine)
{


            APIDavinci_GetSurfaceMemory(canvas, aData);
#ifdef T
        Int32 yaimGetDataStatus = 0;
        MhwYaimBmpDesc* imageDesc = (MhwYaimBmpDesc*) NULL;
        MhwYaimBmpDesc* maskDesc = (MhwYaimBmpDesc*) NULL;
       Card8 *imgData = NULL;
       unsigned char* buffer;


        NETFRONT_TRACE_ENTER("wv_peer_image_getData", NETFRONT_TRACE_MEDIUM, ("image: %d, %d", (Int32)anImage, anIndex));

       *aData = NULL;

       yaimGetDataStatus = MhwYaimGetImageDescriptors ((MhwYaimHandle)anImage,
                 (Card8) anIndex,
                 &imageDesc,
                 &maskDesc);

       if (yaimGetDataStatus != ERR_NONE)
       {
          NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("wv_peer_image_getData():: could not get img data because yaimGetDataStatus == %d", yaimGetDataStatus));
          NETFRONT_TRACE_EXIT("wv_peer_image_getData", NETFRONT_TRACE_MEDIUM, (NULL));
          return SLIM_POLL_ERROR;
       }


       *aNbBytesPerLine = imageDesc->nbBytes;

       buffer = (unsigned char*) imageDesc->tabBuffer;
       MHW_BUFFER_READ_32(buffer, imgData);

       *aData = imgData;

       NETFRONT_TRACE_EXIT("wv_peer_image_getData", NETFRONT_TRACE_MEDIUM, ("-> %ld, %ld, %ld, %ld", imageDesc->width, imageDesc->height, imageDesc->nbBytes, imageDesc->nbPlan));

#endif //T
    return 0;
}




/*! @} *//* end of PeerImage */
#endif
