/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 12
*/

/*
FOS header file for the general helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XEGL_H__
#define __NDS_OSI_XEGL_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <blitter.h>
#include <common.h>

/* Definitions and types. */
/* Texture Component definitions. */
#define XEGL_TEXTURE_COMPONENT_NOT_USED    (0x00)
#define XEGL_TEXTURE_COMPONENT_U           (0x55)
#define XEGL_TEXTURE_COMPONENT_V           (0x56)
#define XEGL_TEXTURE_COMPONENT_Y0          (0x59)
#define XEGL_TEXTURE_COMPONENT_Y1          (0x5A)
#define XEGL_TEXTURE_COMPONENT_A           (0x41)
#define XEGL_TEXTURE_COMPONENT_R           (0x52)
#define XEGL_TEXTURE_COMPONENT_G           (0x47)
#define XEGL_TEXTURE_COMPONENT_B           (0x42)

/* XEGL_VEC_USE structure */
typedef struct XEGL_VEC_USE_cdi
{
    EGLint  x;
    EGLint  y;
    EGLint  z;
    EGLint  w;
} XEGL_VEC_USE;

/* Direct Attachment to Viewport Attribute Definition definitions. */
#define XEGL_VIEWPORT_ATTACHMENT    (0x4000U)

/* Capabilities Version definitions. */
#define XEGL_CAP_V0    (0x00000001U)
#define XEGL_CAP_V1    (0x00000002U)

EGLBoolean xeglInitialise(void);

void xeglTerminate(void);

/*  definitions. */
#define XEGL_QUERY_EXTENSIONS    (0x1U)
#define XEGL_QUERY_VENDOR        (0x2U)
#define XEGL_QUERY_VERSION       (0x3U)

const char * xeglQueryString(EGLDisplay display,
                             EGLint name);

void * xeglGetProcAddress(const char * name);

EGLint xeglGetError(void);

EGLSurface xeglCreateWindowSurface(EGLDisplay display,
                                   EGLConfig config,
                                   uint8_t surface_id,
                                   const EGLint *attrib_list);

EGLBoolean xeglDestroyWindowSurface(EGLDisplay display,
                                    EGLSurface surface);

void xeglGetCapabilitiesExtendedVersions(uint32_t *versions);

/* XeglCapsEx structure */
typedef struct XeglCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} XeglCapsEx;

/* XeglCapsV0 structure */

/* Obsolete:
   The following definition for XeglCapsV0 is obsolete
   as of Issue 3.
   The definition may be removed in a future version of the
   specification and from this header file.
*/
typedef struct XeglCapsV0_cdi
{
    uint32_t  features;
    uint32_t  textureCdiPixelFormats;
} XeglCapsV0;

/* XeglCapsV1 structure */
typedef struct XeglCapsV1_cdi
{
    uint32_t  features;
    uint32_t  textureCdiPixelFormats;
    uint32_t  totalStorageNativePixmap;
} XeglCapsV1;

void xeglGetCapabilitiesExtended(XeglCapsEx *caps);

void xeglGetTextureFormatFromCDIPixelFormat(uint32_t cdiPixelFormat,
                                            XEGL_VEC_USE *vec_use);

typedef enum XEGL_AREA_RESTRICTIONS_FUNCS_cdi
{
    XEGL_AREA_RESTRICTIONS_EGL_KHR_IMAGE = 0
} XEGL_AREA_RESTRICTIONS_FUNCS;

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETAREARESTRICTIONSPROC)(XEGL_AREA_RESTRICTIONS_FUNCS func,
                                                                 EGLint width,
                                                                 EGLint height,
                                                                 EGLint *resize_width,
                                                                 EGLint *resize_height);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLCDISURFACEASSOCIATIONPROC)(uint8_t src_surface_id,
                                                                   uint8_t dest_surface_id);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLCDISURFACEDEASSOCIATEPROC)(uint8_t src_surface_id,
                                                                   uint8_t dest_surface_id);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLCDISURFACEASSOCIATEAREAPROC)(EGLint x,
                                                                     EGLint y,
                                                                     EGLint width,
                                                                     EGLint height);

typedef EGLNativePixmapType (EGLAPIENTRYP PFNXEGLCREATENATIVEPIXMAPPROC)(EGLDisplay display,
                                                                         const EGLint *attrib_list);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLFLUSHNATIVEPIXMAPPROC)(EGLDisplay display,
                                                               EGLNativePixmapType nativePixmap);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLDESTROYNATIVEPIXMAPPROC)(EGLDisplay display,
                                                                 EGLNativePixmapType nativePixmap);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLQUERYNATIVEPIXMAPPROC)(EGLDisplay display,
                                                               EGLNativePixmapType nativePixmap,
                                                               EGLint attribute,
                                                               EGLint *value);


#ifdef EGL_EGLEXT_VERSION
#if (EGL_EGLEXT_VERSION >= 20131204)
				typedef EGLBoolean (EGLAPIENTRYP PFNXEGLQUERYNATIVEPIXMAP64PROC)(EGLDisplay display,
                                                                 EGLNativePixmapType nativePixmap,
                                                                 EGLint attribute,
                                                                 EGLAttribKHR *value);


#endif
#endif

				/* Texture Format definitions. */
#define XEGL_TEXTURE_LAYOUT_1IMG_YUV_CONTIGUOUS    (0x00000001)
#define XEGL_TEXTURE_LAYOUT_1IMG_SPLIT_50Y_50UV    (0x00000002)
#define XEGL_TEXTURE_LAYOUT_2IMG_Y_UV              (0x00000004)
#define XEGL_TEXTURE_LAYOUT_1IMG_RGB_CONTIGUOUS    (0x00000008)
#define XEGL_TEXTURE_LAYOUT_3IMG_Y_U_V             (0x00000010)

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETNUMBERTEXTUREFORMATSPROC)(EGLint *num_textureformats);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETTEXTUREFORMATPROC)(EGLint index,
                                                              EGLint *data_layout,
                                                              XEGL_VEC_USE *vec_use);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETVIDEOIMAGESPROC)(EGLDisplay display,
                                                            EGLint data_layout,
                                                            EGLImageKHR *images_array,
                                                            const EGLint *attrib_list);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLRELEASEVIDEOIMAGESPROC)(EGLDisplay display,
                                                                EGLImageKHR *images_array,
                                                                EGLint data_layout);

typedef void *XEGLStream;

/* Token definitions. */
#define XEGL_STREAM_FIFO_LENGTH_KHR              (0x31FCU)
#define XEGL_PRODUCER_FRAME                      (0x3212U)
#define XEGL_CONSUMER_FRAME                      (0x3213U)
#define XEGL_STREAM_STATE                        (0x3214U)
#define XEGL_STREAM_STATE_CREATED                (0x3215U)
#define XEGL_STREAM_STATE_CONNECTING             (0x3216U)
#define XEGL_STREAM_STATE_EMPTY                  (0x3217U)
#define XEGL_STREAM_STATE_NEW_FRAME_AVAILABLE    (0x3218U)
#define XEGL_STREAM_STATE_OLD_FRAME_AVAILABLE    (0x3219U)
#define XEGL_STREAM_STATE_DISCONNECTED           (0x321AU)
#define XEGL_BAD_STREAM                          (0x321BU)

/*  definitions. */
#define XEGL_NO_STREAM    ((XEGLStream)0)

typedef XEGLStream (EGLAPIENTRYP PFNXEGLCREATESTREAMPROC)(EGLDisplay display,
                                                          const EGLint *attrib_list);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLDESTROYSTREAMPROC)(EGLDisplay display,
                                                           XEGLStream stream);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLQUERYSTREAMPROC)(EGLDisplay display,
                                                         XEGLStream stream,
                                                         EGLint attribute,
                                                         EGLint *value);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERGLTEXTUREPROC)(EGLDisplay display,
                                                                     XEGLStream stream);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERACQUIREPROC)(EGLDisplay display,
                                                                   XEGLStream stream);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERRELEASEPROC)(EGLDisplay display,
                                                                   XEGLStream stream);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERBITMAPPROC)(EGLDisplay display,
                                                                  XEGLStream stream);

typedef BlitterBitmapEx * (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERACQUIREBITMAPPROC)(EGLDisplay display,
                                                                                XEGLStream stream);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERRELEASEBITMAPPROC)(EGLDisplay display,
                                                                         XEGLStream stream);

/*  definitions. */
#define XEGL_BACK_BUFFER_COUNT                        (0xFF01)
#define XEGL_ALPHA_PREMULTIPLIED_COLOUR_COMPONENTS    (0xFF02)

typedef EGLSurface (EGLAPIENTRYP PFNXEGLCREATESTREAMPRODUCERSURFACEPROC)(EGLDisplay display,
                                                                         EGLConfig config,
                                                                         XEGLStream stream,
                                                                         const EGLint *attrib_list);

/* Cross Process Type definitions. */
#define XEGL_CROSS_PROCESS_STREAM           (0x01U)
#define XEGL_CROSS_PROCESS_NATIVE_PIXMAP    (0x02U)

/* XEGLToCrossProcess structure */
typedef struct XEGLToCrossProcess_cdi
{
    uint8_t  requestType;
    union
    {
        XEGLStream           stream;
        EGLNativePixmapType  nativePixmap;
        uint8_t              reserved[64];
    } u;
} XEGLToCrossProcess;

typedef XEGLCrossProcessID (EGLAPIENTRYP PFNXEGLTOCROSSPROCESSIDPROC)(XEGLToCrossProcess *request);

/* XEGLFromCrossProcess structure */
typedef struct XEGLFromCrossProcess_cdi
{
    XEGLCrossProcessID  id;
    uint8_t             requestType;
    union
    {
        XEGLStream           stream;
        EGLNativePixmapType  nativePixmap;
        uint8_t              reserved[64];
    } u;
} XEGLFromCrossProcess;

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLFROMCROSSPROCESSIDPROC)(XEGLFromCrossProcess *request);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERBUFFERPROC)(EGLDisplay display,
                                                                  XEGLStream stream);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERACQUIREBUFFERPROC)(EGLDisplay display,
                                                                         XEGLStream stream,
                                                                         XEGLCrossProcessID *buffer);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERRELEASEBUFFERPROC)(EGLDisplay display,
                                                                         XEGLStream stream,
                                                                         XEGLCrossProcessID buffer);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMCONSUMERBUFFERTOBITMAPPROC)(XEGLCrossProcessID buffer,
                                                                          BlitterBitmapEx *bitmap);

typedef EGLBoolean (EGLAPIENTRYP PFNXEGLSTREAMSETCHANGESTATESYNCPROC)(EGLDisplay display,
                                                                      XEGLStream stream,
                                                                      EGLSyncKHR sync);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XEGL_H__ */
/* End of File. */
