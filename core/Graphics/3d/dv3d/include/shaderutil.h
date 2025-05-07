/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  3D UI Engine
*  Task/Module Name    :  Dv3 3d Framework
*  Description	       : shader related functionalities
*  File Name           :  shaderutil.h
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _SHADERUTIL_H
#define _SHADERUTIL_H

#include "gl2.h"

#ifdef __cplusplus
extern "C" {
#endif

GLuint shaderutil_createShaderObj(GLbyte shaderSrc[], GLenum shaderType);
GLuint shaderutil_createProgramObj(GLuint vertexShader, GLuint fragmentShader);
GLboolean shaderutil_linkProgramObject (GLuint programObject);

#ifdef __cplusplus
}
#endif

#endif //SHADERUTIL_H