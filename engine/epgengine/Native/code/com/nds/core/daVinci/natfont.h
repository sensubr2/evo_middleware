/********************************************************************************
*                                                                             *
*  Project Name        :  davinci/epge                                            *
*  Task/Module Name    :  Fonts                                        *
*  File Name           :  natfont.h                                         *
*  Author              :  Avinash Monappa                                    *
*  Originated          :  5 June 2014                                                    *
*                      :                                                      *
*******************************************************************************/

#ifndef __NAT_FONT__H__
#define __NAT_FONT__H__

#include "natdavinci.h" 

void clearMultiFontObjectPersistentFlags( NatEnv *env ,JNIMultiFont *jniMultiFont);
int JavaStringToCoreString(NatEnv *env, jstring javaString, UBYTE encoding, u32 fontEngineType);
void clearFontObjectPersistentFlag(NatEnv *env, JNIFont *jniFont);

#endif
