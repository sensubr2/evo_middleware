/* *****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  File Name       : davinci_glcompositor.c
*  Description     : It contains compositor functions
*  Author          : MHCGraphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
********************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************/
#include <string.h>
#include <ucos.h>
#include <blitter.h>
#include <common.h>
#include <surface.h>
#include "coretask.h"  /* For driver_sync_sem */
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "cdi_init.h"
#include "cdi_blitter.h"
#include "apigui.h"
#include "apigui32.h"
#include "graphicobject.h"
#include "axtype.h"
#include "davincianimagik.h"
#include "osdrenderingmode.h"
#include "cdi_animagik.h"
#include "cdi_surface.h"
#include "genutil.h"
#include "plane.h"
#include "dal_plane.h"
#include "davinciplane.h"
#include "davinci_compositor.h"
#include "davinciapi.h"
#include "davinciglob.h"	/*hdiTransition_Lock*/

#include "osdflip.h"
#include "shaderutil.h"
#include "davinciPixmapMgr.h"
#include <time.h>

/******* MACROS *******/
#define IS_VIDEO_RUNNING_IN_FULLSCREEN (getViewportWindowWidth() == osdresolution_getInputScreenWidth()&& getViewportWindowHeight() == osdresolution_getInputScreenHeight())
#define IS_STILLPLANE_COMPOSITION_REQUIRED (((surface_isStillplaneEnabled()) && (!isVideoplaneEnabled() || (isVideoplaneEnabled()  && !IS_VIDEO_RUNNING_IN_FULLSCREEN)))? TRUE:FALSE)
#define DV3REF_DBG(__XXX__) 

#if GRAPHICS_DEBUG
#define CHECK_GL_ERROR() { GLenum e = glGetError(); if (e != GL_NO_ERROR){ DBG((CVR_ERR, MOD_DV3D, "__LINE[%d]: GL error = 0x%x \n",__LINE__, e));}}
#else
#define CHECK_GL_ERROR()
#endif

static int32_t CdiCompositeSurfacePlaneOnBackbuffer_glBase(DavinciDynamicPlaneNode *plane);


/********************/


/*****EXTERNS ********/
extern void dv3d_drawQuad(int x1, int y1, int width, int height, unsigned int texId, float texScaleX, float texScaleY, float elapsedTime,  int isStillPlane);
/********************/


/*** DECLARATIONS  & DEFINES ***/
float cmpstn_interval = 0;
int8_t initEGL = 0;
unsigned int enable3dRefresh = 0;
unsigned int enableGLLogs = 1;

int viewport_x =0;
int viewport_y = 0;
int viewport_width = 1280; 
int viewport_height = 1080; 
/*********************/


GLbyte  vShaderStr[] =
    "attribute vec3 a_position;   \n"
    "attribute vec2 a_texcord;    \n"
    "varying vec2 v_texcord;      \n"
    "void main()                  \n"
    "{                            \n"
    "   gl_Position = vec4(a_position,1.0); \n"
    "   v_texcord = a_texcord;   \n"
    "}                           \n";

GLbyte fShaderStr[] =
    "precision mediump float;                           \n"
    "uniform sampler2D u_sampler;                       \n"
    "varying vec2 v_texcord;                            \n"
    "void main()                                        \n"
    "{                                                  \n"
    " vec4 colorInARGB = texture2D(u_sampler, v_texcord); \n"
    " vec4 colorInRGBA = colorInARGB.bgra;                \n"
    " gl_FragColor = colorInRGBA;                        \n"
    "}                                                  \n";

typedef struct Dv3ShaderObjectTag {
    GLuint uiFragShader;
    GLuint uiVertShader;
    GLuint uiProgramObject;
} DV3_SHADER_OBJECT;


typedef struct Dv3DefShaderObjectTag {
    DV3_SHADER_OBJECT shader;
    GLuint gAlphaAttribLoc;
    GLuint positionAttribLoc;
    GLuint texCoordAttribLoc;
    GLint textureUniformeLoc;
} DV3_DEFAULT_SHADER;

DV3_DEFAULT_SHADER dv3DefShader ={0};

static int32_t CreateDv3ShaderObject(DV3_SHADER_OBJECT *dv3Shader, char* progVertShader, char* progFragShader)
{
    // Create the vertex shader object
    dv3Shader->uiVertShader = shaderutil_createShaderObj(progVertShader, GL_VERTEX_SHADER);
    dv3Shader->uiFragShader = shaderutil_createShaderObj(progFragShader,GL_FRAGMENT_SHADER);
    dv3Shader->uiProgramObject = shaderutil_createProgramObj(dv3Shader->uiVertShader, dv3Shader->uiFragShader);

    shaderutil_linkProgramObject(dv3Shader->uiProgramObject);
    glUseProgram(dv3Shader->uiProgramObject);

    return ERR_DAVINCI_OK;
}


static int32_t SetupDefaultShader(DV3_DEFAULT_SHADER *dv3Shader)
{
    CreateDv3ShaderObject(&dv3Shader->shader, vShaderStr, fShaderStr);
    dv3Shader->positionAttribLoc = glGetAttribLocation (dv3Shader->shader.uiProgramObject, "a_position");
    dv3Shader->texCoordAttribLoc = glGetAttribLocation (dv3Shader->shader.uiProgramObject, "a_texcord");
    dv3Shader->textureUniformeLoc = glGetUniformLocation (dv3Shader->shader.uiProgramObject, "u_sampler");
    return ERR_DAVINCI_OK;
}

static const float g_vertexPosition[8] =
{
        -1.0f, -1.0f,
        1.0f, -1.0f,
        -1.0f, 1.0f,
        1.0f, 1.0f,
};

static void Map2DPlaneTexture(DV3_DEFAULT_SHADER *shader, DavinciRect *outputRect, DV3_EGL_SURFACE *pix)
{
    int i=0;
    float textureCoord[8] =
    {
            0, 1 * ((float)(outputRect->height)/(float)(pix->correctedHeight)),
            1* ((float)(outputRect->width)/(float)(pix->correctedWidth)), 1* ((float)(outputRect->height)/(float)(pix->correctedHeight)),
            0, 0,
            1* ((float)(outputRect->width)/(float)(pix->correctedWidth)), 0
    };

    glViewport( outputRect->x, outputRect->y, outputRect->width, outputRect->height);
    glEnable (GL_BLEND);
    glDisable (GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glUseProgram(dv3DefShader.shader.uiProgramObject);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture (GL_TEXTURE_2D, pix->textureId);
    if (EGLAD_STATUS_OK != EGLAdapter_NewTargetTexture2DOES(pix->textureId, pix))
    {
        DBG((CVR_ERR, MOD_DV3D, " EGLAdapter_NewTargetTexture2DOES failed \n"));
    }

    glUniform1i(shader->textureUniformeLoc, 0);
    glVertexAttribPointer(shader->positionAttribLoc, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), g_vertexPosition);
    glEnableVertexAttribArray(shader->positionAttribLoc);
    glVertexAttribPointer(shader->texCoordAttribLoc, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), textureCoord);
    glEnableVertexAttribArray(shader->texCoordAttribLoc);
    glDrawArrays (GL_TRIANGLE_STRIP, 0, 4);
    glDisableVertexAttribArray(shader->positionAttribLoc);
    glDisableVertexAttribArray(shader->texCoordAttribLoc);

}

/********* STUBS *********/
void CDITriggerFullScreenRefreshAndClearPrimaryHShiftDeltaArea(void)
{
 // Stubs
}

void DAL_GetRectAsPerRenderingResolution(DavinciRect dirtyRect, CDISurface *surface, DavinciRect *renderingResolutionRect)
{
    // TODO: Add proper code
}

void getGraphicObjectDirtyRect(DavinciRect *destRect, uint32_t tag)
{
    /*TODO:MV this to subtitle/fingerprint Module*/
    // TODO: Add proper code
}

int32_t DAL_PopulateAnimationData(BlitterBufferEx* srcBuf,
                                  BlitterBufferEx* dstBuf, OperationArea* opArea,
                                  uint32_t color, uint8_t global_blend_factor,
                                  uint32_t blend_rule, uint32_t operation,
                                  DavinciCanvas *srcCanvasToRelease,
                                  DavinciCanvas *dstCanvasToRelease)
{
    // STubs
    return ERR_DAVINCI_OK;
}


/***********************************************/


void updateInputOperationArea(void)
{
    // TODO: Add proper code
    //viewport_width = osdresolution_getOutputScreenWidth();
    //viewport_height = osdresolution_getOutputScreenHeight();
}

void updateOutputOperationArea(void)
{
    // TODO: Add proper code
    //viewport_width = osdresolution_getOutputScreenWidth();
    //viewport_height = osdresolution_getOutputScreenHeight();
}

float getTime(void)
{
    struct timespec ts; 
    clock_gettime(CLOCK_REALTIME, &ts);
    float millisec = (ts.tv_sec *1000) + (ts.tv_nsec/(1000*1000));
    return (millisec/1000); 
}

int32_t CdiCompositeSurfacePlaneOnBackbuffer_glBase(DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    CDISurface *surface = NULL;    
    DavinciRect outputRect = {0};
    
    surface = DavinciPlane_getSurfaceFromPlane(plane);
    if (surface == NULL)
    {
        DBG((CVR_ERR, MOD_DV3D, "surface is NULL \n"));
    }
    
    if (surface->visible == TRUE)
    {
        surface->mem[0] =  daVinciPixmapMgr_Lock(surface->bmhandle);

        if (surface->mem[0] == NULL)
        {
            DBG((CVR_ERR, MOD_DV3D,"surface->mem[0] NULL daVinciHEAP_lock/daVinciPixmapMgr_Lock failed \n"));
            return ERR_DAVINCI_FAILED;
        }

        DV3_EGL_SURFACE * pix = surface->bmhandle; 
        outputRect.x = surface->output.x;
        outputRect.y = surface->output.y;
        outputRect.width = surface->output.w;
        outputRect.height = surface->output.h;
        Map2DPlaneTexture(&dv3DefShader, &outputRect, pix);
    }

    return rc;
}


static int32_t CdiComposePlanesOnBackbuffer(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
    static DavinciRect glPlaneOutRect = { 0};
   
    appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    while (appPlaneGroup != NULL)
    {
        plane = DavinciPlane_getNextActivePlane(appPlaneGroup);   
        while (plane != NULL)
        {
            switch (plane->type)
            {
                case PLANE_TYPE_SURFACE:
                    rc = CdiCompositeSurfacePlaneOnBackbuffer_glBase(plane);
                    if (rc != ERR_DAVINCI_OK)
                    {
                        DBG((CVR_ERR, MOD_DV3D,"CdiCompositeSurfacePlaneOnBackbuffer() failed,  retVal = %d\n", rc));
                    }
                    break;
                case PLANE_TYPE_COLOR:
                /* TODO : Colorplane gl composition not implemented*/
                    rc = ERR_DAVINCI_OK;
                    if (rc != ERR_DAVINCI_OK)
                    {
                       DBG((CVR_ERR, MOD_DV3D,"CdiCompositeColorPlaneOnBackbuffer() failed,  retVal = %d\n", rc));
                    }
                    break;
                case PLANE_TYPE_GL_SCENE:
                    glPlaneOutRect = plane->data.glScenePlane.outputWindow;
                    glViewport(glPlaneOutRect.x, glPlaneOutRect.y, glPlaneOutRect.width, glPlaneOutRect.height);
                    rc = plane->driverProc->pfrenderer((uint32_t) plane->planeID,(float)cmpstn_interval);    //system_get_time()
                    if (rc != DV3D_OK)
                    {
                        DBG((CVR_ERR, MOD_DV3D,"CdiCompositeColorPlaneOnBackbuffer() PLANE_TYPE_GL_SCENE failed,  retVal = %d\n", rc));
                    }
                  
                    break;
                default:
                    DBG((CVR_ERR, MOD_DV3D,"CdiCompositeColorPlaneOnBackbuffer() Invalid plane type"));
                    break;
                    
#ifdef FEATURE_ANIMAGIK
#ifndef FEATURE_ANIMAGIK_V3

                if (animagik_isAnimationBufferDirty() == TRUE) /* FIXME: Even if animation buffer is not dirty, animations need to be composited right?? */
                {
                    rc |= CdiCompositeAnimationOnBackbuffer(plane);
                }
#endif                
#endif /* FEATURE_ANIMAGIK */                    
            }
            plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
        }
        appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    }

    /*TODO:rm */
  //  DV3REF_DBG(("<<CdiComposePlanesOnBackbuffer: rc:%d\n",rc));
    return rc;
}

#ifdef FEATURE_ANIMAGIK
#ifndef FEATURE_ANIMAGIK_V3
int32_t CdiCompositeAnimationOnBackbuffer( DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;

    if (!isAnimationPlaneRequired())
    {
        /* For Global alpha blending Destination has to be Premult So directly using Backbuffer for rendering animations */
        AXHost_RenderAnimationObjects((AX_CLIENT_HANDLE)daVinciAnimagik_GetAnimClient(),(AX_IMAGE_HANDLE)plane->planeID);

    }

    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiCompositeAnimationOnBackbuffer() failed,  retVal = %d\n", rc));
    }
    return rc;
}
#endif
#endif


/*OSD Refresh Task*/
void OSDRefreshTask(void *p)	
{
    osd_surface *OSDOnscreen = NULL;
    OS_EVENT *OSDEventQueue = NULL;
    OS_STATUS err = 0;
    UBYTE error = 0;
    ULONG event = 0;
    OS_PAYLOAD payload = {{0}};
    USHORT payload_size = 0;
    ULONG time_out = 0;

#if defined(OSD_REFRESH_TIMER_USED) && defined(OSD_REFRESH_RATE_CORRECTION)
    ULONG time_before_refresh = 0,timeOffset = 0;
#endif /* OSD_REFRESH_TIMER_USED && OSD_REFRESH_RATE_CORRECTION */

    GLenum glErr= GL_NO_ERROR;
    float current_cmpstn_time = 0;
    static float prev_cmpstn_time = 0;

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &error);
    OSSemPost(driver_sync_sem);

    /*  Set the timeout to be used by this Task, based on
          the switch PLATFORM_GRAPHICS_REFRESH_TIMEOUT_TICKS used for the project */
#ifdef OSD_REFRESH_TIMER_USED
    time_out = OSD_REFRESH_TIMEOUT;
#else
    time_out = OS_NO_TIMEOUT; /* NO TIMEOUTEvent based refresh */
#endif /*OSD_REFRESH_TIMER_USED*/

    for(;;)
    {

     /*
        * Refresh Task normally waits for a msg or for a timout period of OSD_REFRESH_TIMEOUT, to refresh the osd,
        * if OSD_REFRESH_RATE_CORRECTION is defined, then it will wait for (OSD_REFRESH_TIMEOUT-timetaken for osd refresh)
        * to meet the specified refresh rate
        */
#if defined(OSD_REFRESH_TIMER_USED) && defined(OSD_REFRESH_RATE_CORRECTION)
        if(timeOffset < OSD_REFRESH_TIMEOUT)
        {
            time_out = OSD_REFRESH_TIMEOUT - timeOffset;
        }
        else
        {
            time_out = 1; /*Refresh task should give chance to other tasks to run*/
        }
        OSDEventQueue = getPointerToOSDEventQueue();
        err = OSQPendPayload(OSDEventQueue, &event, &payload, &payload_size, time_out);

        time_before_refresh = OSTimeGet();

       
#else
        err = OSQPendPayload(OSDEventQueue, &event, &payload, &payload_size, time_out);
#endif /* OSD_REFRESH_TIMER_USED && OSD_REFRESH_RATE_CORRECTION */

#ifdef REFRESHTASK_ASYN_IFRAME_DECODE
        if (event == IFRAME_DECODE_EVENT )
        {
            event = 0;
            decodeIFrameFromTask((IframeDecodePayload *)(payload.buffer));
        }
#endif
        cdi_refreshLock(0);
        current_cmpstn_time = getTime();
        cmpstn_interval = current_cmpstn_time - prev_cmpstn_time;
     
        OSDOnscreen = surface_getPointerToOnscreenParameters();
        if(OSDOnscreen->isFrozen == FALSE)
        {
            hdiTransition_Lock(0);

#ifdef FEATURE_ANIMAGIK
            RenderPendingAnimationFrames();
#endif /* FEATURE_ANIMAGIK */

            if (1) /* TODO: Check for planes dirty bit also */
            {
                /* Reset the dirty bit. */
                OSDOnscreen->dirty = 0;
                EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetDefaultEGLContext());

                static int isFirstTime = 1;
                if(isFirstTime)
                {
                    SetupDefaultShader(&dv3DefShader);
                    isFirstTime = 0;
                }                

                glViewport(viewport_x, viewport_y, viewport_width, viewport_height);
                glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT);
                glUseProgram(dv3DefShader.shader.uiProgramObject);

                if (IS_STILLPLANE_COMPOSITION_REQUIRED)
                {
                    DV3_EGL_SURFACE *stillPlnPixmap = (DV3_EGL_SURFACE*) daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_STILLPLANE);

                    DavinciRect stillPlnOutputRect = {0};
                    stillPlnOutputRect.width = stillPlnPixmap->reqWidth;
                    stillPlnOutputRect.height = stillPlnPixmap->reqHeight;
                    Map2DPlaneTexture(
                                    &dv3DefShader,
                                    &stillPlnOutputRect,
                                    stillPlnPixmap);
                }

                CdiComposePlanesOnBackbuffer();//compoData
                EGLAdapter_SwapBuffers(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface());
                EGLAdapter_DetachContext();
            }

            hdiTransition_UnLock();
        }
        prev_cmpstn_time = current_cmpstn_time;
        
        cdi_refreshUnLock();


    GRAPHICS_PERFORMANCE_REPORT_TRIGGER;
#if defined(OSD_REFRESH_TIMER_USED) && defined(OSD_REFRESH_RATE_CORRECTION)
            timeOffset = OSTimeGet() - time_before_refresh;
#endif /*OSD_REFRESH_TIMER_USED) && OSD_REFRESH_RATE_CORRECTION*/
    }
}

