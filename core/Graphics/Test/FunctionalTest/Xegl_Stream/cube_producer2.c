/******************************************************************************
 *    (c)2011-2013 Broadcom Corporation
 *
 * This program is the proprietary software of Broadcom Corporation and/or its licensors,
 * and may only be used, duplicated, modified or distributed pursuant to the terms and
 * conditions of a separate, written license agreement executed between you and Broadcom
 * (an "Authorized License").  Except as set forth in an Authorized License, Broadcom grants
 * no license (express or implied), right to use, or waiver of any kind with respect to the
 * Software, and Broadcom expressly reserves all rights in and to the Software and all
 * intellectual property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU
 * HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY
 * NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1.     This program, including its structure, sequence and organization, constitutes the valuable trade
 * secrets of Broadcom, and you shall use all reasonable efforts to protect the confidentiality thereof,
 * and to use this information only in connection with your use of Broadcom integrated circuit products.
 *
 * 2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 * AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 * WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH RESPECT TO
 * THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL IMPLIED WARRANTIES
 * OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE,
 * LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION
 * OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF
 * USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR ITS
 * LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL, INDIRECT, OR
 * EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY RELATING TO YOUR
 * USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM HAS BEEN ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT
 * ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE
 * LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF
 * ANY LIMITED REMEDY.
 *
 * $brcm_Workfile: cube_producer2.c $
 * $brcm_Revision: NDSCDI_Integration/phil_NDSCDI_stream3/1 $
 * $brcm_Date: 10/2/13 4:28p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /BSE_MS/DirecTV_CDI2/callisto/cdi/graphicsNG/xegl_stream_unit_tests/cube_producer2.c $
 *
 * NDSCDI_Integration/phil_NDSCDI_stream3/1   10/2/13 4:28p phil
 * CSP711480: fixing tabs
 *
 * junyang_NDSCDI/1   10/1/13 11:24a junyang
 * CSP711049: XEGL Stream Extension and Cross Process Identifier changes.
 *
 * junyang_NDSCDI/1   9/27/13 10:38a junyang
 * CSP711049:
 * CSP711049: XEGL Stream Extension and Cross Process Identifier changes.
 *
 *****************************************************************************/
#include <EGL/egl.h>
#include <GLES2/gl2.h>
//#include "cornflake.h"
#include "common.h"             /* NDS' header */
//#include <eglext.h>
#include "xegl.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>

/** { START : COPIED FROM rockford's esutils.[ch] */
//#include "cornflake.h"
//#include <gl2ext.h>
//#include <EGL/eglext.h>
//#include <GLES2/gl2.h>
//#include <GLES2/gl2.h>


#include <inttypes.h>
#include <stddef.h>

#include <fcntl.h>
#include "cmmapper.h"

#include "system_common.h"
#include "ipcutil_msg.h"

#include "ipcutil.h"
#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_types.h" /* to pack the parameters to the message */
#include "gfx_ipc_client.h"
//#include "gfx_ipc_client_mgmt.h"
//#include "gfx_ipc_client_memory.h"
//#include "gfx_ipc_client_blit.h"
#include "process.h"


#define FRAME_UPDATE_PERFORMACE_MEASUREMENT (0)
#define USE_IMAGE_KHR (0)
#define VIDEO_TEXTURE_WIDTH        (2 )
#define VIDEO_TEXTURE_HEIGHT    (2 )

static int      streamId = 0xbeef;
static XEGLStream gStream;

static EGLNativePixmapType nativePixmap = NULL;
static uint8_t *cachedNativePixmapAddr = NULL;
static uint32_t nativePixmapStride = 0;
static EGLSurface egl_surface = 0;                         //Window surface

static const Dimension HD = {.width = 1920 / 4,.height = 1080 / 4 };
static const Dimension SD = {.width = 720,.height = 576 };
static bool     blit_video_needed = false;
typedef struct
{
    float           m[4][4];
} ESMatrix;

typedef struct
{
    float           m[3][3];
} ESMatrix3;

static void esTranslate (ESMatrix * result, float tx, float ty, float tz)
{
    result->m[3][0] += (result->m[0][0] * tx + result->m[1][0] * ty + result->m[2][0] * tz);
    result->m[3][1] += (result->m[0][1] * tx + result->m[1][1] * ty + result->m[2][1] * tz);
    result->m[3][2] += (result->m[0][2] * tx + result->m[1][2] * ty + result->m[2][2] * tz);
    result->m[3][3] += (result->m[0][3] * tx + result->m[1][3] * ty + result->m[2][3] * tz);
}

static void esScale (ESMatrix * result, float sx, float sy, float sz)
{
    result->m[0][0] *= sx;
    result->m[0][1] *= sx;
    result->m[0][2] *= sx;
    result->m[0][3] *= sx;

    result->m[1][0] *= sy;
    result->m[1][1] *= sy;
    result->m[1][2] *= sy;
    result->m[1][3] *= sy;

    result->m[2][0] *= sz;
    result->m[2][1] *= sz;
    result->m[2][2] *= sz;
    result->m[2][3] *= sz;
}

static void esMatrixMultiply (ESMatrix * result, ESMatrix * srcA, ESMatrix * srcB)
{
    ESMatrix        tmp;
    int             i;

    for (i = 0; i < 4; i++)
    {
        tmp.m[i][0] = (srcA->m[i][0] * srcB->m[0][0]) +
            (srcA->m[i][1] * srcB->m[1][0]) + (srcA->m[i][2] * srcB->m[2][0]) + (srcA->m[i][3] * srcB->m[3][0]);

        tmp.m[i][1] = (srcA->m[i][0] * srcB->m[0][1]) +
            (srcA->m[i][1] * srcB->m[1][1]) + (srcA->m[i][2] * srcB->m[2][1]) + (srcA->m[i][3] * srcB->m[3][1]);

        tmp.m[i][2] = (srcA->m[i][0] * srcB->m[0][2]) +
            (srcA->m[i][1] * srcB->m[1][2]) + (srcA->m[i][2] * srcB->m[2][2]) + (srcA->m[i][3] * srcB->m[3][2]);

        tmp.m[i][3] = (srcA->m[i][0] * srcB->m[0][3]) +
            (srcA->m[i][1] * srcB->m[1][3]) + (srcA->m[i][2] * srcB->m[2][3]) + (srcA->m[i][3] * srcB->m[3][3]);
    }
    memcpy (result, &tmp, sizeof (ESMatrix));
}

static void esRotate (ESMatrix * result, float angle, float x, float y, float z)
{
    float           sinAngle, cosAngle;
    float           mag = sqrtf (x * x + y * y + z * z);

    sinAngle = sinf (angle * (float) M_PI / 180.0f);
    cosAngle = cosf (angle * (float) M_PI / 180.0f);
    if (mag > 0.0f)
    {
        float           xx, yy, zz, xy, yz, zx, xs, ys, zs;
        float           oneMinusCos;
        ESMatrix        rotMat;

        x /= mag;
        y /= mag;
        z /= mag;

        xx = x * x;
        yy = y * y;
        zz = z * z;
        xy = x * y;
        yz = y * z;
        zx = z * x;
        xs = x * sinAngle;
        ys = y * sinAngle;
        zs = z * sinAngle;
        oneMinusCos = 1.0f - cosAngle;

        rotMat.m[0][0] = (oneMinusCos * xx) + cosAngle;
        rotMat.m[1][0] = (oneMinusCos * xy) - zs;
        rotMat.m[2][0] = (oneMinusCos * zx) + ys;
        rotMat.m[3][0] = 0.0F;

        rotMat.m[0][1] = (oneMinusCos * xy) + zs;
        rotMat.m[1][1] = (oneMinusCos * yy) + cosAngle;
        rotMat.m[2][1] = (oneMinusCos * yz) - xs;
        rotMat.m[3][1] = 0.0F;

        rotMat.m[0][2] = (oneMinusCos * zx) - ys;
        rotMat.m[1][2] = (oneMinusCos * yz) + xs;
        rotMat.m[2][2] = (oneMinusCos * zz) + cosAngle;
        rotMat.m[3][2] = 0.0F;

        rotMat.m[0][3] = 0.0F;
        rotMat.m[1][3] = 0.0F;
        rotMat.m[2][3] = 0.0F;
        rotMat.m[3][3] = 1.0F;

        esMatrixMultiply (result, &rotMat, result);
    }
}

static void esMatrixLoadIdentity (ESMatrix * result)
{
    memset (result, 0x0, sizeof (ESMatrix));
    result->m[0][0] = 1.0f;
    result->m[1][1] = 1.0f;
    result->m[2][2] = 1.0f;
    result->m[3][3] = 1.0f;
}

static void esFrustum (ESMatrix * result, float left, float right, float bottom, float top, float nearZ, float farZ)
{
    float           deltaX = right - left;
    float           deltaY = top - bottom;
    float           deltaZ = farZ - nearZ;
    ESMatrix        frust;

    if ((nearZ <= 0.0f) || (farZ <= 0.0f) || (deltaX <= 0.0f) || (deltaY <= 0.0f) || (deltaZ <= 0.0f))
        return;

    frust.m[0][0] = 2.0f * nearZ / deltaX;
    frust.m[0][1] = frust.m[0][2] = frust.m[0][3] = 0.0f;

    frust.m[1][1] = 2.0f * nearZ / deltaY;
    frust.m[1][0] = frust.m[1][2] = frust.m[1][3] = 0.0f;

    frust.m[2][0] = (right + left) / deltaX;
    frust.m[2][1] = (top + bottom) / deltaY;
    frust.m[2][2] = -(nearZ + farZ) / deltaZ;
    frust.m[2][3] = -1.0f;

    frust.m[3][2] = -2.0f * nearZ * farZ / deltaZ;
    frust.m[3][0] = frust.m[3][1] = frust.m[3][3] = 0.0f;

    esMatrixMultiply (result, &frust, result);
}

static void esPerspective (ESMatrix * result, float fovy, float aspect, float zNear, float zFar)
{
    ESMatrix        m;
    float           sine, cotangent, deltaZ;
    float           radians = fovy / 2.0f * (float) M_PI / 180.0f;

    deltaZ = zFar - zNear;
    sine = sinf (radians);
    if ((deltaZ == 0) || (sine == 0) || (aspect == 0))
    {
        return;
    }
    cotangent = cosf (radians) / sine;

    m.m[0][0] = cotangent / aspect;
    m.m[0][1] = 0;
    m.m[0][2] = 0;
    m.m[0][3] = 0;
    m.m[1][0] = 0;
    m.m[1][1] = cotangent;
    m.m[1][2] = 0;
    m.m[1][3] = 0;
    m.m[2][0] = 0;
    m.m[2][1] = 0;
    m.m[2][2] = -(zFar + zNear) / deltaZ;
    m.m[2][3] = -1;
    m.m[3][0] = 0;
    m.m[3][1] = 0;
    m.m[3][2] = -2 * zNear * zFar / deltaZ;
    m.m[3][3] = 0;

    esMatrixMultiply (result, &m, result);
}

static void esOrtho (ESMatrix * result, float left, float right, float bottom, float top, float nearZ, float farZ)
{
    float           deltaX = right - left;
    float           deltaY = top - bottom;
    float           deltaZ = farZ - nearZ;
    ESMatrix        ortho;

    if ((deltaX == 0.0f) || (deltaY == 0.0f) || (deltaZ == 0.0f))
        return;

    esMatrixLoadIdentity (&ortho);
    ortho.m[0][0] = 2.0f / deltaX;
    ortho.m[3][0] = -(right + left) / deltaX;
    ortho.m[1][1] = 2.0f / deltaY;
    ortho.m[3][1] = -(top + bottom) / deltaY;
    ortho.m[2][2] = -2.0f / deltaZ;
    ortho.m[3][2] = -(nearZ + farZ) / deltaZ;

    esMatrixMultiply (result, &ortho, result);
}

static int esInverse (ESMatrix * in, ESMatrix * out)
{
    float           det_1;
    float           abssum, temp;

#  define PRECISION_LIMIT (1.0e-15)

    /*
     * Calculate the determinant of submatrix A and determine if the
     * the matrix is singular.
     */
    temp = in->m[0][0] * in->m[1][1] * in->m[2][2];
    det_1 = temp;
    abssum = fabsf (temp);
    temp = in->m[1][0] * in->m[2][1] * in->m[0][2];
    det_1 += temp;
    abssum += fabsf (temp);
    temp = in->m[2][0] * in->m[0][1] * in->m[1][2];
    det_1 += temp;
    abssum += fabsf (temp);
    temp = -in->m[2][0] * in->m[1][1] * in->m[0][2];
    det_1 += temp;
    abssum += fabsf (temp);
    temp = -in->m[1][0] * in->m[0][1] * in->m[2][2];
    det_1 += temp;
    abssum += fabsf (temp);
    temp = -in->m[0][0] * in->m[2][1] * in->m[1][2];
    det_1 += temp;
    abssum += fabsf (temp);

    /* Is the submatrix A singular? */
    if ((det_1 == 0.0f) || (fabsf (det_1 / abssum) < PRECISION_LIMIT))
    {
        /* Matrix M has no inverse */
        return 0;
    }
    else
    {
        /* Calculate inverse(A) = adj(A) / det(A) */
        det_1 = 1.0f / det_1;
        out->m[0][0] = (in->m[1][1] * in->m[2][2] - in->m[2][1] * in->m[1][2]) * det_1;
        out->m[1][0] = -(in->m[0][1] * in->m[2][2] - in->m[2][1] * in->m[0][2]) * det_1;
        out->m[2][0] = (in->m[0][1] * in->m[1][2] - in->m[1][1] * in->m[0][2]) * det_1;
        out->m[0][1] = -(in->m[1][0] * in->m[2][2] - in->m[2][0] * in->m[1][2]) * det_1;
        out->m[1][1] = (in->m[0][0] * in->m[2][2] - in->m[2][0] * in->m[0][2]) * det_1;
        out->m[2][1] = -(in->m[0][0] * in->m[1][2] - in->m[1][0] * in->m[0][2]) * det_1;
        out->m[0][2] = (in->m[1][0] * in->m[2][1] - in->m[2][0] * in->m[1][1]) * det_1;
        out->m[1][2] = -(in->m[0][0] * in->m[2][1] - in->m[2][0] * in->m[0][1]) * det_1;
        out->m[2][2] = (in->m[0][0] * in->m[1][1] - in->m[1][0] * in->m[0][1]) * det_1;

        /* Calculate -C * inverse(A) */
        out->m[3][0] = -(in->m[0][3] * out->m[0][0] + in->m[1][3] * out->m[1][0] + in->m[2][3] * out->m[2][0]);
        out->m[3][1] = -(in->m[0][3] * out->m[0][1] + in->m[1][3] * out->m[1][1] + in->m[2][3] * out->m[2][1]);
        out->m[3][2] = -(in->m[0][3] * out->m[0][2] + in->m[1][3] * out->m[1][2] + in->m[2][3] * out->m[2][2]);

        /* Fill in last column */
        out->m[0][3] = out->m[1][3] = out->m[2][3] = 0.0;
        out->m[3][3] = 1.0;

        return 1;
    }
}

/** } END : COPIED FROM rockford's esutils.[ch] */

/** { START : COPIED from rockford's cube.c in opengl library driver */

typedef struct
{
    int             vpW;
    int             vpH;
    int             bpp;
    int             frames;
    int             surfaceId;
    BEGL_BufferFormat format;
    bool            useMultisample;
    bool            usePreservingSwap;
    bool            stretchToFit;
} AppConfig;

GLuint          vbo[2];
GLint           program_object;
GLint           color_loc;
GLint           position_loc;
GLint           mvp_matrix_loc;
ESMatrix        mvp_matrix;
ESMatrix        modelview_matrix;
ESMatrix        projection_matrix;

static volatile bool stop_cube = false;
static bool stop_flag = false;
static pthread_t loop3d;

static AppConfig Configurations[1];
static const unsigned int FRAMES = 0;
static void           *native_window = 0;

ESMatrix        projection_matrix;
ESMatrix        modelview_matrix;
ESMatrix        mvp_matrix;

GLint           mvp_matrix_loc;
GLint           position_loc;
GLint           tc_loc;

GLint           program_object;

#if 0
PFNGLEGLIMAGETARGETTEXTURE2DOESPROC m_glEGLImageTargetTexture2DOES = NULL;
PFNEGLCREATEIMAGEKHRPROC m_eglCreateImageKHR = NULL;
PFNEGLDESTROYIMAGEKHRPROC m_eglDestroyImageKHR = NULL;
EGLImageKHR     m_eglImage = EGL_NO_IMAGE_KHR;
#endif

GLuint          vbo[2];

static const GLfloat cube[] = {
    /*          POSITION                            Texture coord */
    1.000000f, 1.000000f, -1.000000f, 1.000000f, 1.000000f,
    1.000000f, -1.000000f, -1.000000f, 1.000000f, 0.000000f,
    -1.000000f, -1.000000f, -1.000000f, 0.000000f, 0.000000f,
    -1.000000f, 1.000000f, -1.000000f, 0.000000f, 1.000000f,

    -1.000000f, -1.000000f, 1.000000f, 1.000000f, 0.000000f,
    -1.000000f, 1.000000f, 1.000000f, 1.000000f, 1.000000f,
    -1.000000f, 1.000000f, -1.000000f, 0.000000f, 1.000000f,
    -1.000000f, -1.000000f, -1.000000f, 0.000000f, 0.000000f,

    1.000000f, -1.000000f, 1.000000f, 1.000000f, 0.000000f,
    1.000000f, 1.000000f, 1.000001f, 1.000000f, 1.000000f,
    -1.000000f, -1.000000f, 1.000000f, 0.000000f, 0.000000f,
    -1.000000f, 1.000000f, 1.000000f, 0.000000f, 1.000000f,

    1.000000f, -1.000000f, -1.000000f, 0.000000f, 0.000000f,
    1.000000f, 1.000000f, -1.000000f, 0.000000f, 1.000000f,
    1.000000f, -1.000000f, 1.000000f, 1.000000f, 0.000000f,
    1.000000f, 1.000000f, 1.000001f, 1.000000f, 1.000000f,

    1.000000f, 1.000000f, -1.000000f, 1.000000f, 0.000000f,
    -1.000000f, 1.000000f, -1.000000f, 0.000000f, 0.000000f,
    1.000000f, 1.000000f, 1.000001f, 1.000000f, 1.000000f,
    -1.000000f, 1.000000f, 1.000000f, 0.000000f, 1.000000f,

    1.000000f, -1.000000f, -1.000000f, 0.000000f, 0.000000f,
    1.000000f, -1.000000f, 1.000000f, 0.000000f, 1.000000f,
    -1.000000f, -1.000000f, 1.000000f, 1.000000f, 1.000000f,
    -1.000000f, -1.000000f, -1.000000f, 1.000000f, 0.000000f,
};
static const GLushort cube_idx[] = {
    0, 1, 2,
    3, 0, 2,
    4, 5, 6,
    7, 4, 6,
    8, 9, 10,
    9, 11, 10,
    12, 13, 14,
    13, 15, 14,
    16, 17, 18,
    17, 19, 18,
    20, 21, 22,
    23, 20, 22,
};

/* RGB example */
static GLubyte  texture_data[] = {
    255, 0, 0,
    0, 255, 0,
    0, 0, 255,
    0, 0, 0,
};

static GLuint   texID;

/*----------------------------------- */
static uint32_t format_to_bpp (BEGL_BufferFormat f)
{
    uint32_t        bpp = 32;

    switch (f)
    {
            /* TODO add other formats */
        case BEGL_BufferFormat_eA8B8G8R8:
        case BEGL_BufferFormat_eR8G8B8A8:
        case BEGL_BufferFormat_eX8B8G8R8:
        case BEGL_BufferFormat_eR8G8B8X8:
        default:
            bpp = 32;
    }

    return bpp;
}

/* -------------------------------------------------------------------------- */
static bool configure (AppConfig * config, uint32_t width, uint32_t height)
{
    config->useMultisample = true;
    config->usePreservingSwap = false;
    config->stretchToFit = true;
    config->vpW = width;
    config->vpH = height;
    config->bpp = format_to_bpp (config->format);
    config->frames = FRAMES;

    return true;
}

/* -------------------------------------------------------------------------- */
static void InitGLState (void)
{
    /* The shaders */
    const char      vShaderStr[] =
        "uniform mat4   u_mvpMatrix;               \n"
        "attribute vec4 a_position;                \n"
        "attribute vec2 a_tc ;                   \n"
        "varying vec2   v_tc;                   \n"
        "                                          \n"
        "void main()                               \n"
        "{                                         \n"
        "  gl_Position = u_mvpMatrix * a_position; \n"
        "  v_tc = a_tc ;                      \n" "}                                         \n";

    const char      fShaderStr[] =
        "precision mediump float;                  \n"
        "varying vec2 v_tc ;                     \n"
        "uniform sampler2D  tex;                    \n"
        "                                          \n"
        "void main()                               \n"
        "{                                         \n"
        "  gl_FragColor = texture2D(tex, v_tc);     \n"
        "  gl_FragColor.a = 1.0;                    \n" "}                                         \n";

    GLuint          v, f;
    GLint           ret;
    const char     *ff;
    const char     *vv;
    char           *p, *q;

#if USE_IMAGE_KHR
    EGLint          attr_list[] = { EGL_NONE };

    m_glEGLImageTargetTexture2DOES =
        (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC) eglGetProcAddress ("glEGLImageTargetTexture2DOES");
    m_eglCreateImageKHR = (PFNEGLCREATEIMAGEKHRPROC) eglGetProcAddress ("eglCreateImageKHR");
    m_eglDestroyImageKHR = (PFNEGLDESTROYIMAGEKHRPROC) eglGetProcAddress ("eglDestroyImageKHR");

    if (!m_glEGLImageTargetTexture2DOES || !m_eglCreateImageKHR || !m_eglDestroyImageKHR)
        printf ("Warning: EGLImage texturing is not supported\n");
#endif //#if USE_IMAGE_KHR

    glClearDepthf (1.0f);
      glClearColor(0.2f, 0.2f, 0.2f, 1.0f);  /* Gray background */
    //  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);  /* Black background */
   // glClearColor (0.0f, 0.0f, 0.0f, 0.0f);      /* transparent background */

    glEnable (GL_DEPTH_TEST);
    glEnable (GL_CULL_FACE);
    glEnable (GL_TEXTURE_2D);

    /* Create vertex buffer objects */
    glGenBuffers (2, vbo);
    glBindBuffer (GL_ARRAY_BUFFER, vbo[0]);
    glBufferData (GL_ARRAY_BUFFER, sizeof (cube), cube, GL_STATIC_DRAW);
    glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, vbo[1]);
    glBufferData (GL_ELEMENT_ARRAY_BUFFER, sizeof (cube_idx), cube_idx, GL_STATIC_DRAW);

    v = glCreateShader (GL_VERTEX_SHADER);
    f = glCreateShader (GL_FRAGMENT_SHADER);

    ff = fShaderStr;
    vv = vShaderStr;
    glShaderSource (v, 1, &vv, NULL);
    glShaderSource (f, 1, &ff, NULL);

    /* Compile the shaders */
    glCompileShader (v);

    glGetShaderiv (v, GL_COMPILE_STATUS, &ret);
    if (ret == GL_FALSE)
    {
        glGetShaderiv (v, GL_INFO_LOG_LENGTH, &ret);
        p = (char *) alloca (ret);
        glGetShaderInfoLog (v, ret, NULL, p);
        assert (0);
    }
    glCompileShader (f);
    glGetShaderiv (f, GL_COMPILE_STATUS, &ret);
    if (ret == GL_FALSE)
    {
        glGetShaderiv (f, GL_INFO_LOG_LENGTH, &ret);
        q = (char *) alloca (ret);
        glGetShaderInfoLog (f, ret, NULL, q);
        assert (0);
    }

    program_object = glCreateProgram ();
    glAttachShader (program_object, v);
    glAttachShader (program_object, f);

    /* Link the program */
    glLinkProgram (program_object);

    /* Get the attribute locations */
    position_loc = glGetAttribLocation (program_object, "a_position");
    tc_loc = glGetAttribLocation (program_object, "a_tc");

    /* Get the uniform locations */
    mvp_matrix_loc = glGetUniformLocation (program_object, "u_mvpMatrix");

    esMatrixLoadIdentity (&projection_matrix);
    esMatrixLoadIdentity (&modelview_matrix);
    esMatrixLoadIdentity (&mvp_matrix);
    glPixelStorei (GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei (GL_PACK_ALIGNMENT, 1);
    glGenTextures (1, &texID);
    glBindTexture (GL_TEXTURE_2D, texID);
    //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

static void VideoTexturing (void)
{
    EGLDisplay      egl_display = 0;

    EGLint          nativePixmapAttributes[] = {
        EGL_WIDTH, VIDEO_TEXTURE_WIDTH,
        EGL_HEIGHT, VIDEO_TEXTURE_HEIGHT,
        EGL_NATIVE_VISUAL_TYPE, PIXEL_FORMAT_ARGB_8888_PACKED,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_BIND_TO_TEXTURE_RGBA, EGL_TRUE,
        EGL_NATIVE_RENDERABLE, EGL_TRUE,
        EGL_NONE
    };

    egl_display = eglGetDisplay (EGL_DEFAULT_DISPLAY);

#if USE_IMAGE_KHR
    PFNXEGLCREATENATIVEPIXMAPPROC m_xeglCreateNativePixmap = NULL;
    m_xeglCreateNativePixmap = (PFNXEGLCREATENATIVEPIXMAPPROC) xeglGetProcAddress ("xeglCreateNativePixmap");
    if (cachedNativePixmapAddr == NULL && nativePixmap == NULL && m_xeglCreateNativePixmap != NULL)
    {
        printf ("\nCalling to xeglGetAreaRestrictions(), (%d x %d).\n", nativePixmapAttributes[1],
                nativePixmapAttributes[3]);
        xeglGetAreaRestrictions (XEGL_AREA_RESTRICTIONS_EGL_KHR_IMAGE, nativePixmapAttributes[1],
                                 nativePixmapAttributes[3], &nativePixmapAttributes[1], &nativePixmapAttributes[3]);

        printf ("\nCalling to xeglCreateNativePixmap(), (%d x %d).\n", nativePixmapAttributes[1],
                nativePixmapAttributes[3]);
        nativePixmap = (EGLNativePixmapType) m_xeglCreateNativePixmap (egl_display, nativePixmapAttributes);
        if (nativePixmap == NULL)
        {
            CFLAKE_LOGERR ("Failed to create native pixmap");
        }

        printf ("\nCalling xeglQueryNativePixmap() %p.\n", nativePixmap);
        EGLint          height;
        if (xeglQueryNativePixmap (egl_display, nativePixmap, EGL_BITMAP_POINTER_KHR, &cachedNativePixmapAddr))
        {
            printf ("\nget native pixmap cached address %p.\n", (int *) cachedNativePixmapAddr);
        }

        if (xeglQueryNativePixmap (egl_display, nativePixmap, EGL_BITMAP_PITCH_KHR, &nativePixmapStride))
        {
            printf ("\nget native pixmap pitch %d.\n", nativePixmapStride);
        }
    }

    if (nativePixmap && m_eglImage == EGL_NO_IMAGE_KHR)
    {
        EGLint          attr_list[] = { EGL_NONE };
        m_glEGLImageTargetTexture2DOES =
            (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC) eglGetProcAddress ("glEGLImageTargetTexture2DOES");
        m_eglCreateImageKHR = (PFNEGLCREATEIMAGEKHRPROC) eglGetProcAddress ("eglCreateImageKHR");
        m_eglDestroyImageKHR = (PFNEGLDESTROYIMAGEKHRPROC) eglGetProcAddress ("eglDestroyImageKHR");

        if (!m_glEGLImageTargetTexture2DOES || !m_eglCreateImageKHR || !m_eglDestroyImageKHR)
            CFLAKE_LOGERR ("Warning: EGLImage texturing is not supported\n");

        m_eglImage = NULL;

        if (m_eglCreateImageKHR)
            m_eglImage = m_eglCreateImageKHR (eglGetDisplay (EGL_DEFAULT_DISPLAY),
                                              EGL_NO_CONTEXT, EGL_NATIVE_PIXMAP_KHR,
                                              (EGLClientBuffer) nativePixmap, attr_list);

        if (m_eglImage == EGL_NO_IMAGE_KHR)
            CFLAKE_LOGERR ("Failed to create EGLImage\n");

        if (m_eglImage != NULL && m_glEGLImageTargetTexture2DOES != NULL)
            m_glEGLImageTargetTexture2DOES (GL_TEXTURE_2D, m_eglImage);

        memcpy (cachedNativePixmapAddr, texture_data, sizeof (*texture_data));
    }

#else

    glTexImage2D (GL_TEXTURE_2D, 0, GL_RGB, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, texture_data);

#endif //#if USE_IMAGE_KHR

}

/* -------------------------------------------------------------------------- */
static void TerminateGLState (void)
{
    glDeleteProgram (program_object);
    glDeleteBuffers (2, vbo);
}

/* -------------------------------------------------------------------------- */
static void InitGLViewPort (unsigned int width, unsigned int height, float panelAspect, bool stretch)
{
   printf(" setting the viewport of WH [%d %d]  \n",width, height);
//    glViewport (0, 0, width, height);
    glViewport(0, 0, 1280, 720);

    if (stretch)
    {
        esPerspective (&projection_matrix, 45.0f, panelAspect, 100, 1000);
    }
    else
    {
        esPerspective (&projection_matrix, 45.0f, (float) width / (float) height, 100, 1000);
    }

    esMatrixLoadIdentity (&modelview_matrix);
    esTranslate (&modelview_matrix, 0, 0, -500);
    esScale (&modelview_matrix, 100, 100, 100);
}

/* -------------------------------------------------------------------------- */
#define BUFFER_OFFSET(i) ((char *)NULL + (i))
static void Display (void)
{
    EGLint          attr_list[] = { EGL_NONE };
    EGLDisplay      egl_display = 0;

    VideoTexturing ();
#if USE_IMAGE_KHR
    egl_display = eglGetDisplay (EGL_DEFAULT_DISPLAY);
    if (xeglFlushNativePixmap (egl_display, nativePixmap) != EGL_TRUE)
    {
        printf ("\nError: Testing xeglFlushNativePixmap() %p.\n", nativePixmap);
    }
#endif // #if USE_IMAGE_KHR

    /* Rotate the cube */
    esRotate (&modelview_matrix, 1.0f, 1, 0, 0);
    esRotate (&modelview_matrix, 0.5f, 0, 1, 0);

    /* Compute the final MVP by multiplying the model-view and perspective matrices together */
    esMatrixMultiply (&mvp_matrix, &modelview_matrix, &projection_matrix);

    /* Clear all the buffers we asked for during config to ensure fast-path */
    glClear (GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram (program_object);

    /* Enable cube array */
    glBindBuffer (GL_ARRAY_BUFFER, vbo[0]);
    glVertexAttribPointer (position_loc, 3, GL_FLOAT, GL_FALSE, 5 * sizeof (GLfloat), BUFFER_OFFSET (0));
    glVertexAttribPointer (tc_loc, 2, GL_FLOAT, GL_FALSE, 5 * sizeof (GLfloat), BUFFER_OFFSET (3 * sizeof (GLfloat)));
    glEnableVertexAttribArray (position_loc);
    glEnableVertexAttribArray (tc_loc);

    /* Load the MVP matrix */
    glUniformMatrix4fv (mvp_matrix_loc, 1, GL_FALSE, (GLfloat *) & mvp_matrix.m[0][0]);

    glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, vbo[1]);

    /* Finally draw the elements */
    glDrawElements (GL_TRIANGLES, sizeof (cube_idx) / sizeof (GLushort), GL_UNSIGNED_SHORT, BUFFER_OFFSET (0));

    /* Display the framebuffer */
    EGLDisplay      dpy = eglGetCurrentDisplay ();

    if (dpy == EGL_NO_DISPLAY)
    {
	   printf("No current display.");
	   //usleep(20000);
    }
    else
    {
        if (eglSwapBuffers (dpy, eglGetCurrentSurface (EGL_READ)) == EGL_FALSE)
        {
		//	printf("swap buffer failed.\n");
          //  usleep (20000);
        }
        //JUN: TODO:controlling the rate.
        //usleep(10000);

#if USE_IMAGE_KHR
        XEGLToCrossProcess request;
        XEGLCrossProcessID cpId;
        printf ("\n function %s(), line %d.\n", __FUNCTION__, __LINE__);
        request.requestType = XEGL_CROSS_PROCESS_NATIVE_PIXMAP;
        request.u.nativePixmap = nativePixmap;
        gStream = request.u.stream;

        printf ("\n function %s(), line %d, request type = 0x%x, toCrossProcess pixmap 0X%X.\n", __FUNCTION__, __LINE__,
                request.requestType, nativePixmap);
        if ((cpId = XEGLToCrossProcessID (&request)) == 0)
        {
            printf ("\n ---------------- function %s(), line %d failed to generated cross process Id.\n", __FUNCTION__,
                    __LINE__);
        }
        setCrossProcessId (&cpId);
#endif //#if USE_IMAGE_KHR

    }
}

/* -------------------------------------------------------------------------- */
static void BppToChannels (int bpp, int *r, int *g, int *b, int *a)
{
    switch (bpp)
    {
        default:
        case 16:               /* 16-bit RGB (565)  */
            *r = 5;
            *g = 6;
            *b = 5;
            *a = 0;
            break;

        case 32:               /* 32-bit RGBA       */
            *r = 8;
            *g = 8;
            *b = 8;
            *a = 8;
            break;

        case 24:               /* 24-bit RGB        */
            *r = 8;
            *g = 8;
            *b = 8;
            *a = 0;
            break;
    }
}
static int32_t *plane = NULL;

/* -------------------------------------------------------------------------- */
static bool InitEGL (NativeWindowType egl_win, const AppConfig * config)
{
    EGLDisplay      egl_display = 0;
    EGLContext      egl_context = 0;
    EGLConfig      *egl_config;
    EGLint          major_version;
    EGLint          minor_version;
    int             config_select = 0;
    int             configs;

    /*
     * Specifies the required configuration attributes.
     * An EGL "configuration" describes the pixel format and type of
     * surfaces that can be used for drawing.
     * For now we just want to use a 16 bit RGB surface that is a
     * Window surface, i.e. it will be visible on screen. The list
     * has to contain key/value pairs, terminated with EGL_NONE.
     */
    int             want_red = 0;
    int             want_green = 0;
    int             want_blue = 0;
    int             want_alpha = 0;

    BppToChannels (config->bpp, &want_red, &want_green, &want_blue, &want_alpha);

    /*
     * Step 1 - Get the EGL display.
     */
    egl_display = eglGetDisplay (EGL_DEFAULT_DISPLAY);
    if (egl_display == EGL_NO_DISPLAY)
    {
        printf ("eglGetDisplay() failed, did you register any exclusive displays\n");
        return false;
    }

    /*
     * Step 2 - Initialize EGL.
     * EGL has to be initialized with the display obtained in the
     * previous step. We cannot use other EGL functions except
     * eglGetDisplay and eglGetError before eglInitialize has been
     * called.
     */
    if (!eglInitialize (egl_display, &major_version, &minor_version))
    {
        printf ("eglInitialize() failed\n");
        return false;
    }

    /*
     * Step 3 - Get the number of configurations to correctly size the array
     * used in step 4
     */
    if (!eglGetConfigs (egl_display, NULL, 0, &configs))
    {
        printf ("eglGetConfigs() failed\n");
        return false;
    }

    egl_config = (EGLConfig *) alloca (configs * sizeof (EGLConfig));

    /*
     * Step 4 - Find a config that matches all requirements.
     * eglChooseConfig provides a list of all available configurations
     * that meet or exceed the requirements given as the second
     * argument.
     */

    {
        const int       NUM_ATTRIBS = 21;
        EGLint         *attr = (EGLint *) malloc (NUM_ATTRIBS * sizeof (EGLint));
        int             i = 0;

        attr[i++] = EGL_RED_SIZE;
        attr[i++] = want_red;
        attr[i++] = EGL_GREEN_SIZE;
        attr[i++] = want_green;
        attr[i++] = EGL_BLUE_SIZE;
        attr[i++] = want_blue;
        attr[i++] = EGL_ALPHA_SIZE;
        attr[i++] = want_alpha;
        attr[i++] = EGL_DEPTH_SIZE;
        attr[i++] = 24;
        attr[i++] = EGL_STENCIL_SIZE;
        attr[i++] = 0;
        attr[i++] = EGL_SURFACE_TYPE;
        attr[i++] = EGL_WINDOW_BIT;
        attr[i++] = EGL_RENDERABLE_TYPE;
        attr[i++] = EGL_OPENGL_ES2_BIT;

        if (config->useMultisample)
        {
            attr[i++] = EGL_SAMPLE_BUFFERS;
            attr[i++] = 1;
            attr[i++] = EGL_SAMPLES;
            attr[i++] = 4;
        }

        attr[i++] = EGL_NONE;

        assert (i <= NUM_ATTRIBS);

        if (!eglChooseConfig (egl_display, attr, egl_config, configs, &configs) || (configs == 0))
        {
            printf ("eglChooseConfig() failed");
            return false;
        }

        free (attr);
    }

    for (config_select = 0; config_select < configs; config_select++)
    {
        /*
         * Configs with deeper color buffers get returned first by eglChooseConfig.
         * Applications may find this counterintuitive, and need to perform additional processing on the list of
         * configs to find one best matching their requirements. For example, specifying RGBA depths of 565
         * could return a list whose first config has a depth of 888.
         */

        /* Check that config is an exact match */
        EGLint          red_size, green_size, blue_size, alpha_size, depth_size;

        eglGetConfigAttrib (egl_display, egl_config[config_select], EGL_RED_SIZE, &red_size);
        eglGetConfigAttrib (egl_display, egl_config[config_select], EGL_GREEN_SIZE, &green_size);
        eglGetConfigAttrib (egl_display, egl_config[config_select], EGL_BLUE_SIZE, &blue_size);
        eglGetConfigAttrib (egl_display, egl_config[config_select], EGL_ALPHA_SIZE, &alpha_size);
        eglGetConfigAttrib (egl_display, egl_config[config_select], EGL_DEPTH_SIZE, &depth_size);

        if ((red_size == want_red) &&
            (green_size == want_green) && (blue_size == want_blue) && (alpha_size == want_alpha))
        {
            printf ("Selected config #%d: R=%d G=%d B=%d A=%d Depth=%d\n",
                    config_select, red_size, green_size, blue_size, alpha_size, depth_size);
            break;
        }
    }

    if (config_select == configs)
    {
        printf ("No suitable configs found\n");
        return false;
    }

    /*
     * Step 5 - Create a surface to draw to.
     * Use the config picked in the previous step and the native window
     * handle to create a window surface.
     */

    printf ("\n function %s(), line %d.\n", __FUNCTION__, __LINE__);
    if (0)
    {
        egl_surface =
            (EGLSurface) xeglCreateWindowSurface (egl_display, egl_config[config_select],
                                                  config->surfaceId /*HD_SurfaceId */ , NULL);
    }
    else
    {
        int             i = 0;
        GraphicsClientParams params;
        params.handle = 1;
        params.pf_allocate = malloc;
        params.pf_free = free;
        int32_t status;
        GFXPlaneParams  inputPlaneParams;
        GFXPlaneDescription  outputPlaneDescription;
     //   int32_t *plane = NULL;
        void **planeHandle = &plane;
        int32_t clientID = 1;
        EGLint          attr[6];
        attr[i++] = EGL_WIDTH; attr[i++] = HD.width;
        attr[i++] = EGL_HEIGHT; attr[i++] = HD.height;
        attr[i++] = EGL_NONE;

        inputPlaneParams.type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;
        inputPlaneParams.u.xeglStreamParams.area.x = 0;
        inputPlaneParams.u.xeglStreamParams.area.y = 0;
        inputPlaneParams.u.xeglStreamParams.area.width = 1280;
        inputPlaneParams.u.xeglStreamParams.area.height = 720;
        inputPlaneParams.u.xeglStreamParams.zOrder = 1;
        inputPlaneParams.u.xeglStreamParams.eglDisplay = egl_display;
        inputPlaneParams.u.xeglStreamParams.eglConfig = egl_config[config_select];
        inputPlaneParams.u.xeglStreamParams.eglSurfaceAttrib = attr;

        status = GFX_createPlane(clientID, &inputPlaneParams,planeHandle, &outputPlaneDescription);
        if (status == CLIENT_ERROR_OK)
        {
            printf("GFX_createPlane PASSED, %d\n", status);
            egl_surface = outputPlaneDescription.u.eglSurfaceInfo.eglSurface;
            printf("EGL SURFACE [%p] \n",outputPlaneDescription.u.eglSurfaceInfo.eglSurface);
            printf("Actual Width[%d] \n",outputPlaneDescription.u.eglSurfaceInfo.actualWidth);
            printf("Actual Height[%d] \n",outputPlaneDescription.u.eglSurfaceInfo.actualHeight);

            status = GFX_showPlane(clientID, plane);
            if (status == CLIENT_ERROR_OK)
            {
                printf("GFX_showPlane PASSED, %d\n", status);
            }
            else
            {
               printf(" GFX_showPlane FAILED, %d\n", status);
            }

        }
        else
        {
            printf(" GFX_createPlane FAILED, %d\n", status);
        }
    }

    /*
     * Step 6 - Create a context.
     * EGL has to create a context for OpenGL ES. Our OpenGL ES resources
     * like textures will only be valid inside this context (or shared contexts)
     */
    {
        EGLint          ctx_attrib_list[3] = {
            EGL_CONTEXT_CLIENT_VERSION, 2,      /* For ES2 */
            EGL_NONE
        };

        egl_context = eglCreateContext (egl_display, egl_config[config_select], EGL_NO_CONTEXT, ctx_attrib_list);
        if (egl_context == EGL_NO_CONTEXT)
        {
         printf("eglCreateContext() failed");
            return false;
        }
    }

    /*
     * Step 7 - Bind the context to the current thread and use our
     * window surface for drawing and reading.
     * We need to specify a surface that will be the target of all
     * subsequent drawing operations, and one that will be the source
     * of read operations. They can be the same surface.
     */
    eglMakeCurrent (egl_display, egl_surface, egl_surface, egl_context);

    eglSwapInterval (egl_display, 1);

    return true;
}

/* -------------------------------------------------------------------------- */
static void terminate_egl (void)
{
    EGLDisplay      eglDisplay;
    /* Terminate EGL */
    eglDisplay = eglGetDisplay (EGL_DEFAULT_DISPLAY);
    eglMakeCurrent (eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglTerminate (eglDisplay);
}

/* -------------------------------------------------------------------------- */
static bool InitDisplay (float *aspect, const AppConfig * config)
{
    printf ("InitDisplay useMultisample=%u usePreservingSwap=%u stretchToFit=%u"
            " vpW=%d vpH=%d bpp=%d frames=%d surface#%d\n", config->useMultisample,
            config->usePreservingSwap, config->stretchToFit, config->vpW,
            config->vpH, config->bpp, config->frames, config->surfaceId);

    *aspect = (float) config->vpW / (float) config->vpH;

    /* Initialise EGL now we have a 'window' */
    if (!InitEGL (NULL, config))
        return false;

    return true;
}

#if FRAME_UPDATE_PERFORMACE_MEASUREMENT

/* Calculates the difference between start and end and returns it. Units are
 * milliseconds.
 *
 * Rewritten very slightly, but this function is borrowed from Asterisk.org,
 * part of their time.h file. See
 * http://www.asterisk.org/doxygen/time_8h-source.html for more details.
 */
static int tvdiff_ms (struct timeval start, struct timeval end)
{
    return ((end.tv_sec - start.tv_sec) * 1000) + (((1000000 + end.tv_usec - start.tv_usec) / 1000) - 1000);
}

#define GET_TIME_START gettimeofday(&start_tv, NULL)
#define GET_TIME_END gettimeofday(&end_tv, NULL)
#else
#define GET_TIME_START
#define GET_TIME_END
#endif //#if FRAME_UPDATE_PERFORMACE_MEASUREMENT

/* -------------------------------------------------------------------------- */
static void    *mainloop_3d (void *param)
{
    AppConfig      *config = (AppConfig *) param;
    float           panelAspect = 1.0f;
    struct timeval  start_tv, end_tv;
    int             i = 0, interval = 0;

    if (InitDisplay (&panelAspect, config))
    {
        InitGLState ();
        InitGLViewPort (config->vpW, config->vpH, panelAspect, config->stretchToFit);

        while (!stop_cube)
        {
            GET_TIME_START;
            Display ();
            GET_TIME_END;

#if FRAME_UPDATE_PERFORMACE_MEASUREMENT
            interval += tvdiff_ms (start_tv, end_tv);
            i++;
            /* Print out the average */
            if (i >= 50)
            {
                printf ("\t\t%i milliseconds from start to end \n", interval / i);
                i = 0;
                interval = 0;
            }
#endif //#if FRAME_UPDATE_PERFORMACE_MEASUREMENT
        }
    }

    printf ("\nSTOP 3D rendering ...\n\n");

    glFlush ();
    TerminateGLState ();
    printf ("\nTerminated GL state ...\n\n");
    terminate_egl ();
    printf ("\nTerminated EGL ...\n\n");

    printf ("\nDestroy stream at producer, produce buffers will be removed.");
    xeglDestroyStream (eglGetDisplay (EGL_DEFAULT_DISPLAY), gStream);

    return NULL;
}
static BEGL_BufferFormat convert_cdi_format (uint32_t cdiformat)
{
    BEGL_BufferFormat f;

    switch (cdiformat)
    {
            /* TODO */
        default:
            f = BEGL_BufferFormat_eA8B8G8R8;
            break;
    }

    return f;
}

static int             rotating_cube (uint32_t width, uint32_t height, uint32_t cdiformat)
{
    AppConfig      *config = &Configurations[0];
    float           panelAspect = 1.0f;

    config->format = convert_cdi_format (cdiformat);

    (void) configure (config, width, height);

    if (pthread_create (&loop3d, NULL, mainloop_3d, config) != 0)
    {
        fprintf (stderr, "cannot spawn main loop 3d thread.\n");
    }

    return 0;
}

/** } END : COPIED from rockford's cube.c in opengl library driver */
/* -------------------------------------------------------------------------- */
/* main code, using cornflake library.                                        */
/* -------------------------------------------------------------------------- */
#define HD_1280 (0)             /* HD_1920 otherwise */

//void test_3d_cube_slave (int argc, char *argv[])
static void test_3d_cube_slave(void)
{

    const Dimension SD = {.width = 720,.height = 576 };
#if HD_1280
    const Dimension HD = {.width = 1280,.height = 720 };
#else
    const Dimension HD = {.width = 1920 / 4,.height = 1080 / 4 };
#endif

    if (rotating_cube (HD.width, HD.height, PIXEL_FORMAT_ABGR_8888_PACKED_PREMULT) == 0)
    {
      //printf("Hit ENTER to exit.");
        //cflake_waitkeypressed ();
        /* Wait for 3D main loop to finish. */
        if(stop_flag == true)
        {
        stop_cube = true;
        pthread_join (loop3d, NULL);
    }
   }

   printf(" return from rotating_cube \n");
    return;
}

extern int MHC_IPC_CLIENT_Init(void);

//int main(int argc, char *argv[])
int xegl_init1(void)
{
    uint32_t        xegl_versions;
    XeglCapsEx      xegl_caps_ex;
    XeglCapsV0      xeglCaps_V1;

    if (xeglInitialise () != EGL_TRUE)
    {
        printf ("Error: xeglInitialise()\n");
    }

    xeglGetCapabilitiesExtendedVersions (&xegl_versions);
    if (xegl_versions & XEGL_CAP_V1)
    {
        printf ("\n XEGL supports XEGL_CAP_V1.\n");
    }

    xeglCaps_V1.textureCdiPixelFormats = 0;
    xegl_caps_ex.version = XEGL_CAP_V1;
    xegl_caps_ex.capability = &xeglCaps_V1;
    xegl_caps_ex.capabilitySize = sizeof (XeglCapsV1);

    xeglGetCapabilitiesExtended (&xegl_caps_ex);
    printf ("\n Xegl caps textureCdiPixelFormats = 0x%x\n", xeglCaps_V1.textureCdiPixelFormats);
	stop_flag = false;
    stop_cube = false;
//	test_3d_cube_slave(argc - 1, &argv[1]);
	test_3d_cube_slave();


	//xeglDestroyWindowSurface(eglGetDisplay(EGL_DEFAULT_DISPLAY), egl_surface);
	//xeglTerminate();

    return 0;
}


extern int xegl_deinit1(void)
{
    int32_t status;
    int32_t  clientID = 1;
    stop_flag = true;
    //status = GFX_destroyPlane(CLIENTID, plane);
    status = GFX_hidePlane(clientID, plane);
    if (status == CLIENT_ERROR_OK)
    {
        printf("GFX_hidePlane PASSED, %d\n", status);
#if 1
        status = GFX_destroyPlane(clientID, plane);
    if (status == CLIENT_ERROR_OK)
    {
            printf("GFX_destroyPlane PASSED, %d\n", status);
    }
    else
        {
            printf("GFX_destroyPlane FAILED, %d\n", status);
        }
#endif
    }
}

