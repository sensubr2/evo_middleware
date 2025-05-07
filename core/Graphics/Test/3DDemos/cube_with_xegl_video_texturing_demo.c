/******************************************************************************
 *    (c)2011 Broadcom Corporation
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
 *  $brcm_Workfile: cube_with_xegl_video_texturing.c $
 *  $brcm_Revision: junyang_NDSCDI/3 $
 *  $brcm_Date: 11/14/11 12:37p $
 *
 *  Revision History:
 *
 *  $brcm_Log: /BSE_MS/DirecTV_CDI2/callisto/cdi/graphicsNG/cube_with_xegl_video_texturing.c $
 *
 * junyang_NDSCDI/3   11/14/11 12:37p junyang
 * CSP469894: CSPCSP473040: change to texture with BBC News.
 *
 * junyang_NDSCDI/2   10/21/11 5:02p junyang
 * CSP466559:.
 *
 *****************************************************************************/
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include "common.h" /* NDS' header */
#include <eglext.h>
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

#include <blitter.h>
#include <surface.h>
#include <gl2ext.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2.h>

#define VIDEO_TEXTURE_WIDTH		(512 )
#define VIDEO_TEXTURE_HEIGHT	(512 )

static EGLNativePixmapType nativePixmap = NULL;
static uint8_t              *cachedNativePixmapAddr = NULL;
static uint32_t             nativePixmapStride = 0;

static const Dimension HD = { .width = 1920, .height = 1080};
static const Dimension SD = { .width =  720, .height =  576};
static bool blit_video_needed = false;

typedef struct
{
	float m[4][4];
} ESMatrix;

typedef struct
{
	float m[3][3];
} ESMatrix3;

void esTranslate(ESMatrix *result, float tx, float ty, float tz)
{
	result->m[3][0] += (result->m[0][0] * tx + result->m[1][0] * ty + result->m[2][0] * tz);
	result->m[3][1] += (result->m[0][1] * tx + result->m[1][1] * ty + result->m[2][1] * tz);
	result->m[3][2] += (result->m[0][2] * tx + result->m[1][2] * ty + result->m[2][2] * tz);
	result->m[3][3] += (result->m[0][3] * tx + result->m[1][3] * ty + result->m[2][3] * tz);
}

void esScale(ESMatrix *result, float sx, float sy, float sz)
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

void esMatrixMultiply(ESMatrix *result, ESMatrix *srcA, ESMatrix *srcB)
{
	ESMatrix tmp;
	int i;

	for (i=0; i<4; i++)
	{
		tmp.m[i][0] =	(srcA->m[i][0] * srcB->m[0][0]) +
						(srcA->m[i][1] * srcB->m[1][0]) +
						(srcA->m[i][2] * srcB->m[2][0]) +
						(srcA->m[i][3] * srcB->m[3][0]) ;

		tmp.m[i][1] =	(srcA->m[i][0] * srcB->m[0][1]) +
						(srcA->m[i][1] * srcB->m[1][1]) +
						(srcA->m[i][2] * srcB->m[2][1]) +
						(srcA->m[i][3] * srcB->m[3][1]) ;

		tmp.m[i][2] =	(srcA->m[i][0] * srcB->m[0][2]) +
						(srcA->m[i][1] * srcB->m[1][2]) +
						(srcA->m[i][2] * srcB->m[2][2]) +
						(srcA->m[i][3] * srcB->m[3][2]) ;

		tmp.m[i][3] =	(srcA->m[i][0] * srcB->m[0][3]) +
						(srcA->m[i][1] * srcB->m[1][3]) +
						(srcA->m[i][2] * srcB->m[2][3]) +
						(srcA->m[i][3] * srcB->m[3][3]) ;
	}
	memcpy(result, &tmp, sizeof(ESMatrix));
}

void esRotate(ESMatrix *result, float angle, float x, float y, float z)
{
	float sinAngle, cosAngle;
	float mag = sqrtf(x * x + y * y + z * z);

	sinAngle = sinf(angle * (float)M_PI / 180.0f);
	cosAngle = cosf(angle * (float)M_PI / 180.0f);
	if (mag > 0.0f)
	{
		float xx, yy, zz, xy, yz, zx, xs, ys, zs;
		float oneMinusCos;
		ESMatrix rotMat;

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

		esMatrixMultiply(result, &rotMat, result);
	}
}

void esMatrixLoadIdentity(ESMatrix *result)
{
	memset(result, 0x0, sizeof(ESMatrix));
	result->m[0][0] = 1.0f;
	result->m[1][1] = 1.0f;
	result->m[2][2] = 1.0f;
	result->m[3][3] = 1.0f;
}

void esFrustum(ESMatrix *result, float left, float right, float bottom, float top, float nearZ, float farZ)
{
	float deltaX = right - left;
	float deltaY = top - bottom;
	float deltaZ = farZ - nearZ;
	ESMatrix frust;

	if ((nearZ <= 0.0f) || (farZ <= 0.0f) ||
		(deltaX <= 0.0f) || (deltaY <= 0.0f) || (deltaZ <= 0.0f))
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

	esMatrixMultiply(result, &frust, result);
}

void esPerspective(ESMatrix *result, float fovy, float aspect, float zNear, float zFar)
{
	ESMatrix m;
	float sine, cotangent, deltaZ;
	float radians = fovy / 2.0f * (float)M_PI / 180.0f;

	deltaZ = zFar - zNear;
	sine = sinf(radians);
	if ((deltaZ == 0) || (sine == 0) || (aspect == 0))
	{
		return;
	}
	cotangent = cosf(radians) / sine;

	m.m[0][0] = cotangent / aspect; m.m[0][1] =                          0; m.m[0][2] =                          0; m.m[0][3] =  0;
	m.m[1][0] =                  0; m.m[1][1] =                  cotangent; m.m[1][2] =                          0; m.m[1][3] =  0;
	m.m[2][0] =                  0; m.m[2][1] =                          0; m.m[2][2] =   -(zFar + zNear) / deltaZ; m.m[2][3] = -1;
	m.m[3][0] =                  0; m.m[3][1] =                          0; m.m[3][2] = -2 * zNear * zFar / deltaZ; m.m[3][3] =  0;

	esMatrixMultiply(result, &m, result);
}

void esOrtho(ESMatrix *result, float left, float right, float bottom, float top, float nearZ, float farZ)
{
	float deltaX = right - left;
	float deltaY = top - bottom;
	float deltaZ = farZ - nearZ;
	ESMatrix ortho;

	if ((deltaX == 0.0f) || (deltaY == 0.0f) || (deltaZ == 0.0f))
		return;

	esMatrixLoadIdentity(&ortho);
	ortho.m[0][0] = 2.0f / deltaX;
	ortho.m[3][0] = -(right + left) / deltaX;
	ortho.m[1][1] = 2.0f / deltaY;
	ortho.m[3][1] = -(top + bottom) / deltaY;
	ortho.m[2][2] = -2.0f / deltaZ;
	ortho.m[3][2] = -(nearZ + farZ) / deltaZ;

	esMatrixMultiply(result, &ortho, result);
}

int esInverse(ESMatrix * in, ESMatrix * out)
{
	float det_1;
	float abssum, temp;

#  define PRECISION_LIMIT (1.0e-15)

	/*
	Calculate the determinant of submatrix A and determine if the
	the matrix is singular.
	*/
	temp =  in->m[0][0] * in->m[1][1] * in->m[2][2];
	det_1 = temp; abssum = fabsf(temp);
	temp =  in->m[1][0] * in->m[2][1] * in->m[0][2];
	det_1 += temp; abssum += fabsf(temp);
	temp =  in->m[2][0] * in->m[0][1] * in->m[1][2];
	det_1 += temp; abssum += fabsf(temp);
	temp = -in->m[2][0] * in->m[1][1] * in->m[0][2];
	det_1 += temp; abssum += fabsf(temp);
	temp = -in->m[1][0] * in->m[0][1] * in->m[2][2];
	det_1 += temp; abssum += fabsf(temp);
	temp = -in->m[0][0] * in->m[2][1] * in->m[1][2];
	det_1 += temp; abssum += fabsf(temp);

	/* Is the submatrix A singular? */
	if ((det_1 == 0.0f) || (fabsf(det_1 / abssum) < PRECISION_LIMIT))
	{
		/* Matrix M has no inverse */
		return 0;
	}
	else
	{
		/* Calculate inverse(A) = adj(A) / det(A) */
		det_1 = 1.0f / det_1;
		out->m[0][0] =   (in->m[1][1] * in->m[2][2] - in->m[2][1] * in->m[1][2]) * det_1;
		out->m[1][0] = - (in->m[0][1] * in->m[2][2] - in->m[2][1] * in->m[0][2]) * det_1;
		out->m[2][0] =   (in->m[0][1] * in->m[1][2] - in->m[1][1] * in->m[0][2]) * det_1;
		out->m[0][1] = - (in->m[1][0] * in->m[2][2] - in->m[2][0] * in->m[1][2]) * det_1;
		out->m[1][1] =   (in->m[0][0] * in->m[2][2] - in->m[2][0] * in->m[0][2]) * det_1;
		out->m[2][1] = - (in->m[0][0] * in->m[1][2] - in->m[1][0] * in->m[0][2]) * det_1;
		out->m[0][2] =   (in->m[1][0] * in->m[2][1] - in->m[2][0] * in->m[1][1]) * det_1;
		out->m[1][2] = - (in->m[0][0] * in->m[2][1] - in->m[2][0] * in->m[0][1]) * det_1;
		out->m[2][2] =   (in->m[0][0] * in->m[1][1] - in->m[1][0] * in->m[0][1]) * det_1;

		/* Calculate -C * inverse(A) */
		out->m[3][0] = - (in->m[0][3] * out->m[0][0] +
						  in->m[1][3] * out->m[1][0] +
						  in->m[2][3] * out->m[2][0]);
		out->m[3][1] = - (in->m[0][3] * out->m[0][1] +
						  in->m[1][3] * out->m[1][1] +
						  in->m[2][3] * out->m[2][1]);
		out->m[3][2] = - (in->m[0][3] * out->m[0][2] +
						  in->m[1][3] * out->m[1][2] +
						  in->m[2][3] * out->m[2][2]);

		/* Fill in last column */
		out->m[0][3] = out->m[1][3] = out->m[2][3] = 0.0;
		out->m[3][3] = 1.0;

		return 1;
	}
}
/** } END : COPIED FROM rockford's esutils.[ch] */

/** { START : COPIED from rockford's cube.c in opengl library driver */



GLuint vbo[2];
GLint program_object;
GLint color_loc;
GLint position_loc;
GLint mvp_matrix_loc;
ESMatrix mvp_matrix;
ESMatrix modelview_matrix;
ESMatrix projection_matrix;


static volatile bool stop_cube = false;
static pthread_t loop3d;
static pthread_t blit_video_thread;


const unsigned int FRAMES  = 0;
void  *native_window       = 0;

GLint tc_loc;

PFNGLEGLIMAGETARGETTEXTURE2DOESPROC m_glEGLImageTargetTexture2DOES = NULL;
PFNEGLCREATEIMAGEKHRPROC            m_eglCreateImageKHR = NULL;
PFNEGLDESTROYIMAGEKHRPROC           m_eglDestroyImageKHR = NULL;
EGLImageKHR       					m_eglImage = EGL_NO_IMAGE_KHR;

#define USE_IMAGE_KHR (1)


static const GLfloat cube[] = {
   /*          POSITION                            Texture coord */
    1.000000f,  1.000000f, -1.000000f,   1.000000f, 1.000000f ,
    1.000000f, -1.000000f, -1.000000f, 	 1.000000f, 0.000000f,
   -1.000000f, -1.000000f, -1.000000f, 	 0.000000f,	0.000000f,
   -1.000000f,  1.000000f, -1.000000f,	 0.000000f, 1.000000f,

   -1.000000f, -1.000000f,  1.000000f,	 1.000000f, 0.000000f,
   -1.000000f,  1.000000f,  1.000000f,   1.000000f, 1.000000f,
   -1.000000f,  1.000000f, -1.000000f,   0.000000f, 1.000000f,
   -1.000000f, -1.000000f, -1.000000f,   0.000000f, 0.000000f,

    1.000000f, -1.000000f,  1.000000f,   1.000000f, 0.000000f,
    1.000000f,  1.000000f,  1.000001f,   1.000000f, 1.000000f,
   -1.000000f, -1.000000f,  1.000000f,   0.000000f, 0.000000f,
   -1.000000f,  1.000000f,  1.000000f,   0.000000f, 1.000000f,

    1.000000f, -1.000000f, -1.000000f,   0.000000f, 0.000000f,
    1.000000f,  1.000000f, -1.000000f,   0.000000f, 1.000000f,
    1.000000f, -1.000000f,  1.000000f,   1.000000f, 0.000000f,
    1.000000f,  1.000000f,  1.000001f,   1.000000f, 1.000000f,

    1.000000f,  1.000000f, -1.000000f,   1.000000f, 0.000000f,
   -1.000000f,  1.000000f, -1.000000f,   0.000000f, 0.000000f,
    1.000000f,  1.000000f,  1.000001f,   1.000000f, 1.000000f,
   -1.000000f,  1.000000f,  1.000000f,   0.000000f, 1.000000f,

    1.000000f, -1.000000f, -1.000000f,   0.000000f, 0.000000f,
    1.000000f, -1.000000f,  1.000000f,   0.000000f, 1.000000f,
   -1.000000f, -1.000000f,  1.000000f,   1.000000f, 1.000000f,
   -1.000000f, -1.000000f, -1.000000f,   1.000000f, 0.000000f,
};

static const GLushort cube_idx[] = {
    0,  1,  2,
    3,  0,  2,
    4,  5,  6,
    7,  4,  6,
    8,  9, 10,
    9, 11, 10,
   12, 13, 14,
   13, 15, 14,
   16, 17, 18,
   17, 19, 18,
   20, 21, 22,
   23, 20, 22,
};

static GLubyte texture_data[] = {
	255, 0, 0, 255,
	0, 255, 0,255,
	0, 0, 255,255,
	0, 255, 255,255,
	255, 0, 0,255,
	0, 255, 0,255,
	0, 0, 255,255,
	0, 0, 0,255,
};
static GLuint texID;


/* -------------------------------------------------------------------------- */
void InitGLState(void)
{
	/* The shaders */
	const char vShaderStr[] =
	"uniform mat4   u_mvpMatrix;               \n"
	"attribute vec4 a_position;                \n"
	"attribute vec2 a_tc ;                   \n"
	"varying vec2   v_tc;                   \n"
	"                                          \n"
	"void main()                               \n"
	"{                                         \n"
	"  gl_Position = u_mvpMatrix * a_position; \n"
	"  v_tc = a_tc ;                      \n"
	"}                                         \n";

	const char fShaderStr[] =
	"precision mediump float;                  \n"
	"varying vec2 v_tc ;                     \n"
	"uniform sampler2D  tex;					\n"
	"                                          \n"
	"void main()                               \n"
	"{                                         \n"
	"  gl_FragColor = texture2D(tex, v_tc);     \n"
	"  gl_FragColor.a = 1.0;                    \n"
	"}                                         \n";

	GLuint     v, f;
	GLint      ret;
	const char *ff;
	const char *vv;
	char       *p, *q;


	glClearDepthf(1.0f);
	glClearColor(0.2f, 0.2f, 0.2f, 1.0f);  /* Gray background */

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glEnable(GL_TEXTURE_2D);

	/* Create vertex buffer objects */
	glGenBuffers(2, vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo[0]);
	glBufferData(GL_ARRAY_BUFFER, sizeof(cube), cube, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo[1]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cube_idx), cube_idx, GL_STATIC_DRAW);

	v = glCreateShader(GL_VERTEX_SHADER);
	f = glCreateShader(GL_FRAGMENT_SHADER);

	ff = fShaderStr;
	vv = vShaderStr;
	glShaderSource(v, 1, &vv, NULL);
	glShaderSource(f, 1, &ff, NULL);

	/* Compile the shaders */
	glCompileShader(v);

	glGetShaderiv(v, GL_COMPILE_STATUS, &ret);
	if (ret == GL_FALSE)
	{
		glGetShaderiv(v, GL_INFO_LOG_LENGTH, &ret);
		p = (char *)alloca(ret);
		glGetShaderInfoLog(v, ret, NULL, p);
		assert(0);
	}
	glCompileShader(f);
	glGetShaderiv(f, GL_COMPILE_STATUS, &ret);
	if (ret == GL_FALSE)
	{
		glGetShaderiv(f, GL_INFO_LOG_LENGTH, &ret);
		q = (char *)alloca(ret);
		glGetShaderInfoLog(f, ret, NULL, q);
		assert(0);
	}

	program_object = glCreateProgram();
	glAttachShader(program_object, v);
	glAttachShader(program_object, f);

	/* Link the program */
	glLinkProgram(program_object);

	/* Get the attribute locations */
	position_loc = glGetAttribLocation(program_object, "a_position");
	tc_loc = glGetAttribLocation(program_object, "a_tc");

	/* Get the uniform locations */
	mvp_matrix_loc = glGetUniformLocation(program_object, "u_mvpMatrix");

	esMatrixLoadIdentity(&projection_matrix);
	esMatrixLoadIdentity(&modelview_matrix);
	esMatrixLoadIdentity(&mvp_matrix);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);

	glGenTextures(1, &texID);
	glBindTexture(GL_TEXTURE_2D, texID);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}


/* -------------------------------------------------------------------------- */
void TerminateGLState(void)
{
   glDeleteProgram(program_object);
   glDeleteBuffers(2, vbo);
}
/* -------------------------------------------------------------------------- */
void InitGLViewPort(unsigned int width, unsigned int height, float panelAspect, bool stretch)
{
   glViewport(0, 0, width, height);

   if (stretch)
   {
      esPerspective(&projection_matrix, 45.0f, panelAspect, 100, 1000);
   }
   else
   {
      esPerspective(&projection_matrix, 45.0f, (float)width / (float)height, 100, 1000);
   }

   esMatrixLoadIdentity(&modelview_matrix);
   esTranslate(&modelview_matrix, 0, 0, -500);
   esScale(&modelview_matrix, 100, 100, 100);
}


int dv3Test_setupShader/*roatatingCube() replaced */
   (  uint32_t width,
      uint32_t height )
{
    float panelAspect = (float)width/(float)height;;
    /* Setup the local state for this demo */
    InitGLState();
    InitGLViewPort(width, height, panelAspect, 1 /*config->stretchToFit*/);

    return 0;
}

/** } END : COPIED from rockford's cube.c in opengl library driver */
/* -------------------------------------------------------------------------- */
/* main code, using cornflake library.                                        */
/* -------------------------------------------------------------------------- */
#define HD_1280 (0) /* HD_1920 otherwise */


#if 0

static void blit_video_stop(void)
{
   if (blit_video_needed)
   {
      blit_video_needed = false;
      pthread_join(blit_video_thread,NULL);
   }
}
#endif /* #if 0 */


/****************** BRB Port ********************/
static void *dv3Test_blit_video_loop(void * videoSurfaceID)
{
    uint32_t h,w;
    BlitterResizeAreaOperation ResizeOP = {0};
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };

     printf("BRB: dv3Test_blit_video_loop => START \n");
    for (;;)
    {
        w = temp_getVideoSurfaceWidth((int)videoSurfaceID);

        h = temp_getVideoSurfaceHeight((int)videoSurfaceID);

        /* TODO: callback rather than poll */
        if (w != 0 && h != 0)
        {
            break;
        }
        else
        {
            printf("\n BRB: dv3Test_blit_video_loop() Invalid VideoSize(%d x %d)\n", w, h);
        }

        usleep(100000);
    }

   printf("\n BRB: VideoLoop dv3Test_blit_video_loop() VideoSize(%d x %d) to native pixmap cachedNativePixmapAddr[0x%x] blit_video_needed[%d].\n",
            w,
            h,
            cachedNativePixmapAddr,
            blit_video_needed);

   while (blit_video_needed /*&& cachedNativePixmapAddr*/)
   {
      static uint32_t index = 0;


      /* blit from video surface ... */
      ResizeOP.src.type = BLITTER_BUFFER_TYPE_EX_SURFACE;
      ResizeOP.src.buffer.surface.surfaceId = videoSurfaceID;
      ResizeOP.srcArea.position.x = 0;
      ResizeOP.srcArea.position.y = 0;
      ResizeOP.srcArea.dimension.width = w;
      ResizeOP.srcArea.dimension.height = h;


      /* blit to native pixmap */
      ResizeOP.dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
      ResizeOP.dst.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ABGR_8888_PACKED; // when used as source, there is no blending rule to match
      ResizeOP.dst.buffer.bitmap.clut = NULL;
      ResizeOP.dst.buffer.bitmap.clutPixelFormat = 0;
      ResizeOP.dst.buffer.bitmap.data = cachedNativePixmapAddr;
      ResizeOP.dst.buffer.bitmap.numBytesPerLine = nativePixmapStride;
	  ResizeOP.dst.buffer.bitmap.dimension.width = VIDEO_TEXTURE_WIDTH;
      ResizeOP.dst.buffer.bitmap.dimension.height = VIDEO_TEXTURE_HEIGHT;
      ResizeOP.dstArea.position.x = 0;
      ResizeOP.dstArea.position.y = 0;
      ResizeOP.dstArea.dimension.width = VIDEO_TEXTURE_WIDTH;
      ResizeOP.dstArea.dimension.height = VIDEO_TEXTURE_HEIGHT;
	  ResizeOP.globalBlendingFactor = 0xFF;

    operation.operation = BLITTER_OPERATION_RESIZE_AREA;
    operation.parameters = &ResizeOP;
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;

    Blitter_Lock(0);

    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
    {
        printf("BRB=> [VideoLoop] dv3Test_blit_video_loop() ResizeArea failed: errno = %d \n", errno);
    }
    else
    {
        printf("BRB=> [VideoLoop] dv3Test_blit_video_loop() ResizeArea SUCCESS\n");
    }

    Blitter_UnLock();

      //TODO: pending to DECODER_FRAME_PRESENTED_EVENTs instead.
      usleep(20000);

   }

   return NULL;
}


static void dv3Test_VideoTexturing(int videoSurfaceID)
{
	EGLDisplay egl_display      = 0;

    unsigned int w = 0, h =0;
    for (;;)
    {
        w = temp_getVideoSurfaceWidth(videoSurfaceID);

        h = temp_getVideoSurfaceHeight(videoSurfaceID);

        /* TODO: callback rather than poll */
        if (w != 0 && h != 0)
        {
            break;
        }
        else
        {
            printf("\n BRB: 3DLoop dv3Test_VideoTexturing() Invalid VideoSize(%d x %d)\n", w, h);
        }

        usleep(100000);
    }

   printf("\n BRB: [3DLoop] dv3Test_VideoTexturing() VideoSize(%d x %d) to native pixmap.\n", w, h);

	EGLint nativePixmapAttributes [] =
	{
		EGL_WIDTH, VIDEO_TEXTURE_WIDTH,
		EGL_HEIGHT, VIDEO_TEXTURE_HEIGHT,
		EGL_NATIVE_VISUAL_TYPE, PIXEL_FORMAT_ABGR_8888_PACKED,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
		EGL_BIND_TO_TEXTURE_RGBA, EGL_TRUE,
		EGL_NATIVE_RENDERABLE, EGL_TRUE,
		EGL_NONE
	};

	egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);

	PFNXEGLCREATENATIVEPIXMAPPROC m_xeglCreateNativePixmap = NULL;
	m_xeglCreateNativePixmap = (PFNXEGLCREATENATIVEPIXMAPPROC)xeglGetProcAddress("xeglCreateNativePixmap");

	if (blit_video_needed && cachedNativePixmapAddr == NULL && nativePixmap == NULL && m_xeglCreateNativePixmap != NULL)
	{
		printf("\n BRB: dv3Test_VideoTexturing() => Calling to xeglGetAreaRestrictions(), (%d x %d).\n", nativePixmapAttributes[1], nativePixmapAttributes[3]);
		xeglGetAreaRestrictions(XEGL_AREA_RESTRICTIONS_EGL_KHR_IMAGE, nativePixmapAttributes[1], nativePixmapAttributes[3],
							   &nativePixmapAttributes[1], &nativePixmapAttributes[3]);

		printf("\n BRB: dv3Test_VideoTexturing() => Calling to xeglCreateNativePixmap(), (%d x %d).\n", nativePixmapAttributes[1], nativePixmapAttributes[3]);
		nativePixmap = (EGLNativePixmapType)m_xeglCreateNativePixmap(egl_display, nativePixmapAttributes);
		if (nativePixmap == NULL)
		{
			printf("\n BRB: dv3Test_VideoTexturing() => Failed to create native pixmap");
		}

		printf("\n BRB: dv3Test_VideoTexturing() => Calling xeglQueryNativePixmap() %p.\n", nativePixmap);
		EGLint height;
		if (xeglQueryNativePixmap ( egl_display, nativePixmap, EGL_BITMAP_POINTER_KHR , &cachedNativePixmapAddr))
		{
			printf("\n BRB: dv3Test_VideoTexturing() => get native pixmap cached address %p.\n", (int*)cachedNativePixmapAddr);
		}

		if (xeglQueryNativePixmap ( egl_display, nativePixmap, EGL_BITMAP_PITCH_KHR , &nativePixmapStride))
		{
			printf("\n BRB: dv3Test_VideoTexturing() => get native pixmap pitch %d.\n", nativePixmapStride);
		}
	}

#if USE_IMAGE_KHR

	if (nativePixmap && m_eglImage == EGL_NO_IMAGE_KHR)
	{
		EGLint attr_list[] = { EGL_NONE};
		m_glEGLImageTargetTexture2DOES = (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)eglGetProcAddress("glEGLImageTargetTexture2DOES");
		m_eglCreateImageKHR = (PFNEGLCREATEIMAGEKHRPROC)eglGetProcAddress("eglCreateImageKHR");
		m_eglDestroyImageKHR = (PFNEGLDESTROYIMAGEKHRPROC)eglGetProcAddress("eglDestroyImageKHR");

		if (!m_glEGLImageTargetTexture2DOES || !m_eglCreateImageKHR || !m_eglDestroyImageKHR)
		{
			printf("\n BRB: dv3Test_VideoTexturing() => Warning: EGLImage texturing is not supported\n");
		}

		m_eglImage = NULL;

		if (m_eglCreateImageKHR)
		{
			m_eglImage = m_eglCreateImageKHR(eglGetDisplay(EGL_DEFAULT_DISPLAY),
											 EGL_NO_CONTEXT, EGL_NATIVE_PIXMAP_KHR,
											 (EGLClientBuffer)nativePixmap, attr_list);
        }
        else
        {
            printf("\n BRB: dv3Test_VideoTexturing() => m_eglCreateImageKHR not supported \n");
        }

		if (m_eglImage == EGL_NO_IMAGE_KHR)
			printf("\n BRB: dv3Test_VideoTexturing() => Failed to create EGLImage\n");

		if (m_eglImage != NULL && m_glEGLImageTargetTexture2DOES != NULL)
			m_glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, m_eglImage);
	}

#else

	// glTexImage2D mode.
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, nativePixmapAttributes[1], nativePixmapAttributes[3], 0, GL_RGBA, GL_UNSIGNED_BYTE, cachedNativePixmapAddr);

#endif //#if USE_IMAGE_KHR
}

#define BUFFER_OFFSET(i) ((char *)NULL + (i))
void dv3Test_Display(void)
{
	EGLint attr_list[] = { EGL_NONE };
	EGLDisplay egl_display      = 0;

	dv3Test_VideoTexturing(getVideoSurfaceID());

#if USE_IMAGE_KHR
	egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (xeglFlushNativePixmap ( egl_display, nativePixmap ) != EGL_TRUE)
	{
		printf("\nError: Testing xeglFlushNativePixmap() %p.\n", nativePixmap);
	}
#endif // #if USE_IMAGE_KHR

   /* Rotate the cube */
   esRotate(&modelview_matrix, 1.0f, 1, 0, 0);
   esRotate(&modelview_matrix, 0.5f, 0, 1, 0);

   /* Compute the final MVP by multiplying the model-view and perspective matrices together */
   esMatrixMultiply(&mvp_matrix, &modelview_matrix, &projection_matrix);

   /* Clear all the buffers we asked for during config to ensure fast-path */
   glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

   glUseProgram(program_object);

   glBindTexture(GL_TEXTURE_2D, texID);

   /* Enable cube array */
   glBindBuffer(GL_ARRAY_BUFFER, vbo[0]);
   glVertexAttribPointer(position_loc, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), BUFFER_OFFSET(0));
   glVertexAttribPointer(tc_loc, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), BUFFER_OFFSET(3 * sizeof(GLfloat)));
   glEnableVertexAttribArray(position_loc);
   glEnableVertexAttribArray(tc_loc);

   /* Load the MVP matrix */
   glUniformMatrix4fv(mvp_matrix_loc, 1, GL_FALSE, (GLfloat*)&mvp_matrix.m[0][0]);

   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo[1]);

   /* Finally draw the elements */
   glDrawElements(GL_TRIANGLES, sizeof(cube_idx) / sizeof(GLushort), GL_UNSIGNED_SHORT, BUFFER_OFFSET(0));

   /* Display the framebuffer */
   eglSwapBuffers(eglGetCurrentDisplay(), eglGetCurrentSurface(EGL_READ));
}


static void *dv3Test_mainloop_3d(void *unused)
{
   printf("BRB: dv3Test_mainloop_3d => START \n");
   cdi_refreshLock(0);
	EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetDefaultEGLContext());

  glViewport(0, 0, (GLint) osdresolution_getOutputScreenWidth(), (GLint) osdresolution_getOutputScreenHeight());

   while (!stop_cube)
   {
      dv3Test_Display();
   }

   	EGLAdapter_DetachContext();
	cdi_refreshUnLock();

   printf("BRB: dv3Test_mainloop_3d => STOP ...\n\n");


   return NULL;
}

void dv3Test_run3DCubeLoop()
{
    printf("BRB: dv3Test_run3DCubeLoop Enter>> Create Video Tex map 3D thread  \n");

    if (pthread_create(&loop3d, NULL, dv3Test_mainloop_3d, NULL) != 0)
    {
        printf("BRB: dv3Test_run3DCubeLoop=> dv3Test_mainloop_3d() Could not create a thread.\n");
    }

    printf("BRB: dv3Test_run3DCubeLoop Exit>> Video Tex map 3D thread - Success \n");

}

static void dv3Test_blit_video_start(void *params)
{
    printf("BRB: dv3Test_blit_video_start Enter>> Create video blit thread \n");
    if (pthread_create(&blit_video_thread, NULL, dv3Test_blit_video_loop, (void*)getVideoSurfaceID()) != 0)
    {
        printf("Could not create a thread.\n");
        return;
    }

    printf("BRB: dv3Test_blit_video_start Exit>> Video blit thread created successfully \n");

    blit_video_needed = true;
}

/* Demo main */
void dv3Test_OpenGLVideoTexturingMain()
{
    printf("BRB=> dv3Test_OpenGLVideoTexturingMain() ENTER >>\n");
    dv3Test_blit_video_start(NULL);
	EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetDefaultEGLContext());

    dv3Test_setupShader(
                    osdresolution_getOutputScreenWidth(),
                    osdresolution_getOutputScreenHeight());
   	EGLAdapter_DetachContext();

    dv3Test_run3DCubeLoop();
    printf("BRB=> dv3Test_OpenGLVideoTexturingMain() EXIT  >>\n");

}

