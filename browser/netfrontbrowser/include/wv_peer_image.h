
#ifndef _NF_WV_IMAGE_H
#define _NF_WV_IMAGE_H

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       wv_peer_image.h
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



#include <slim/libcore.h>

void wv_peer_image_init(void);
void wv_peer_image_term(void);
slim_int wv_peer_image_create(slim_int  aPixelFormat, slim_byte *  aClut, slim_int  aClutFormat, 
                         slim_word  aNbColor, slim_opaque  aClutMatcher, slim_opaque*   anImage);
void wv_peer_image_destroy(slim_opaque anImage);
slim_int wv_peer_image_add_data(slim_opaque anImage, slim_byte *anAddress, slim_word aLength);
slim_int wv_peer_image_resume(slim_opaque anImage);
slim_int wv_peer_image_getAnimationDescription(slim_opaque anImage, slim_int* aNbLoops, slim_half* aNbElements);
void wv_peer_image_getImageCoordinates(slim_opaque anImage, slim_half anIndex, slim_short *aX, slim_short *aY, slim_half *aWidth, slim_half *aHeight);
void wv_peer_image_getBackgroundColor(slim_opaque anImage, slim_half anIndex, slim_bool *aTransparentFlag,
						  slim_word *aBackgroundColor);
void wv_peer_image_isImageOpaque(slim_opaque anImage, slim_half anIndex, slim_bool *aIsOpaque);
slim_int wv_peer_image_getData(slim_opaque anImage, slim_half anIndex, slim_byte **aData, slim_word *aNbBytesPerLine);
slim_int wv_peer_image_getFrameDelayTime(slim_opaque anImage, slim_int frameNumber);


/*! @} *//* end of PeerImage */

#endif /*_NF_WV_IMAGE_H*/


