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
*  File Name           :  shaderutil.cpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#include "shaderutil.h"
#include "type.h"

GLuint shaderutil_createShaderObj(GLbyte shaderSrc[], GLenum shaderType)
{
	GLuint shader;
	GLint compiled;

	shader = glCreateShader(shaderType);

	if(shader ==0)
	{
//		printf("Error creating shader obj \n");
	}

	glShaderSource(shader, 1, &shaderSrc, NULL);

	glCompileShader(shader);

	glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

	if (!compiled)
	{
		GLint infoLen = 0;
		glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);

		if(infoLen > 1)
		{
			char *infoLog = malloc(sizeof(char) * infoLen);

			glGetShaderInfoLog(shader, infoLen, NULL, infoLog);

			//printf("Error compiling shader : %s\n", infoLog);
			free(infoLog);
		}
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}
GLuint shaderutil_createProgramObj(GLuint vertexShader, GLuint fragmentShader)
{
	GLuint programObject;

	programObject = glCreateProgram();
	if(programObject == 0)
	{
	//	printf("Error creating program object \n");
	
	}
	glAttachShader(programObject, vertexShader);
	glAttachShader(programObject, fragmentShader);



	return programObject;
}

GLboolean shaderutil_linkProgramObject (GLuint programObject)
{
	GLuint linked;

	glLinkProgram(programObject);
	glGetProgramiv(programObject, GL_LINK_STATUS, &linked);
	if(!linked)
	{
		GLint infoLen;

		glGetProgramiv(programObject, GL_INFO_LOG_LENGTH, &infoLen);

		if(infoLen > 1)
		{

		char *infoLog = (char*) malloc(sizeof(char) * infoLen);

		glGetProgramInfoLog(programObject, infoLen, NULL, infoLog);

		//printf("Error Linking Shader : %s\n", infoLog);

		free(infoLog);

		}
		glDeleteProgram(programObject);
		return GL_FALSE;
	}
	return GL_TRUE;
}

