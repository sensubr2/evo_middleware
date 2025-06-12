/*
Copyright ((c)) NDS Limited 2011

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

*/
/* xegl.h */

#ifndef  __xegl_h
#define  __xegl_h

#define XEGL_CAP_V0                                     (0x00000001)
#define XEGL_CAP_V1                                     (0x00000002)

#define XEGL_QUERY_EXTENSIONS                                 (0x1U)
#define XEGL_QUERY_VENDOR                                     (0x2U)
#define XEGL_QUERY_VERSION                                    (0x3U)

#define XEGL_TEXTURE_LAYOUT_1IMG_YUV_CONTIGUOUS         (0x00000001)
#define XEGL_TEXTURE_LAYOUT_1IMG_SPLIT_50Y_50UV         (0x00000002)
#define XEGL_TEXTURE_LAYOUT_2IMG_Y_UV                   (0x00000004)
#define XEGL_TEXTURE_LAYOUT_1IMG_RGB_CONTIGUOUS         (0x00000008)
#define XEGL_TEXTURE_LAYOUT_3IMG_Y_U_V                  (0x00000010)

#define XEGL_TEXTURE_COMPONENT_NOT_USED                       (0x00)
#define XEGL_TEXTURE_COMPONENT_U                              (0x55)
#define XEGL_TEXTURE_COMPONENT_V                              (0x56)
#define XEGL_TEXTURE_COMPONENT_Y0                             (0x59)
#define XEGL_TEXTURE_COMPONENT_Y1                             (0x5A)

#define XEGL_TEXTURE_COMPONENT_A                              (0x41)
#define XEGL_TEXTURE_COMPONENT_R                              (0x52)
#define XEGL_TEXTURE_COMPONENT_G                              (0x47)
#define XEGL_TEXTURE_COMPONENT_B                              (0x42)

typedef struct {
    EGLint x, y, z, w;
}XEGL_VEC_USE;

typedef struct
{
    uint32_t features;
    uint32_t textureCdiPixelFormats;
}XeglCapsV0;

typedef struct
{
    uint32_t features;
    uint32_t textureCdiPixelFormats;
    uint32_t totalStorageNativePixmap;
}XeglCapsV1;

typedef struct
{
    uint32_t version;
    void *capability;
    uint32_t capabilitySize;
}XeglCapsEx;

void xeglGetCapabilitiesExtendedVersions(uint32_t *versions);
void xeglGetCapabilitiesExtended(XeglCapsEx *caps);

EGLBoolean xeglInitialise(void);
void xeglTerminate(void);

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

void xeglGetTextureFormatFromCDIPixelFormat(uint32_t cdiPixelFormat,
                                            XEGL_VEC_USE *vec_use);

typedef enum
{
    XEGL_AREA_RESTRICTIONS_EGL_KHR_IMAGE = 0
} XEGL_AREA_RESTRICTIONS_FUNCS;

/*
EGLBoolean xeglGetAreaRestrictions(XEGL_AREA_RESTRICTIONS_FUNCS func, 
                         EGLint width,
                         EGLint height,
                         EGLint *resize_width,
                         EGLint *resize_height);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETAREARESTRICTIONSPROC)
                         (XEGL_AREA_RESTRICTIONS_FUNCS func,
                         EGLint width,
                         EGLint height,
                         EGLint *resize_width,
                         EGLint *resize_height);

/*
EGLBoolean xeglCDISurfaceAssociation(
                                     uint8_t src_surface_id,
                                     uint8_t dest_surface_id);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLCDISURFACEASSOCIATIONPROC)
                                     (uint8_t src_surface_id,
                                     uint8_t dest_surface_id);

/*
EGLBoolean xeglCDISurfaceDeAssociate(
                                     uint8_t src_surface_id,
                                     uint8_t dest_surface_id);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLCDISURFACEDEASSOCIATEPROC)
                                     (uint8_t src_surface_id,
                                     uint8_t dest_surface_id);

/*
EGLBoolean xeglCDISurfaceAssociateArea(
                                     EGLint x,
                                     EGLint y,
                                     EGLint width,
                                     EGLint height);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLCDISURFACEASSOCIATEAREAPROC)
                                     (EGLint x,
                                      EGLint y,
                                      EGLint width,
                                      EGLint height);
/*
EGLNativePixmapType xeglCreateNativePixmap(EGLDisplay display,
                                  const EGLint * attrib_list);
*/
typedef EGLNativePixmapType (EGLAPIENTRYP PFNXEGLCREATENATIVEPIXMAPPROC)
                                  (EGLDisplay display,
                                  const EGLint * attrib_list);

/*
EGLBoolean xeglFlushNativePixmap(EGLDisplay display,
                                  EGLNativePixmapType nativePixmap);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLFLUSHNATIVEPIXMAPPROC)
                                 (EGLDisplay display,
                                  EGLNativePixmapType nativePixmap);

/*
EGLBoolean xeglDestroyNativePixmap(EGLDisplay display,
                                   EGLNativePixmapType nativePixmap);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLDESTROYNATIVEPIXMAPPROC)
                                  (EGLDisplay display,
                                   EGLNativePixmapType nativePixmap);

/*
EGLBoolean xeglQueryNativePixmap( EGLDisplay display,
                                    EGLNativePixmapType nativePixmap,
                                    EGLint attribute,
                                    EGLint *value);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLQUERYNATIVEPIXMAPPROC)
                                   (EGLDisplay display,
                                    EGLNativePixmapType nativePixmap,
                                    EGLint attribute,
                                    EGLint *value );

/* 
EGLBoolean xeglGetNumberTextureFormats(
                                   EGLint *num_textureformats);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETNUMBERTEXTUREFORMATSPROC)
                                  (EGLint *num_textureformats);

/*
EGLBoolean xeglGetTextureFormat(
                                 EGLint index,
                                 EGLint *data_layout,
                                 XEGL_VEC_USE *vec_use);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETTEXTUREFORMATPROC)
                                  (EGLint index,
                                   EGLint *data_layout,
                                   XEGL_VEC_USE *vec_use);

/*
EGLBoolean xeglGetVideoImages(
                                    EGLDisplay display,
                                    EGLint data_layout,
                                    EGLImageKHR* images_array,
                                    const EGLint *attrib_list);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLGETVIDEOIMAGESPROC) 
                                   (EGLDisplay display,
                                    EGLint data_layout,
                                    EGLImageKHR *images_array,
                                    const EGLint *attrib_list);

/*
EGLBoolean xeglReleaseVideoImages(EGLDisplay display,
                                        EGLImageKHR* images_array,
                                        EGLint data_layout);
*/
typedef EGLBoolean (EGLAPIENTRYP PFNXEGLRELEASEVIDEOIMAGESPROC)
                                       (EGLDisplay display,
                                        EGLImageKHR* images_array,
                                        EGLint data_layout);


#endif /* __xegl_h */

