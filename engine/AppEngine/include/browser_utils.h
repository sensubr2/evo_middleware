/************************ *****************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2021                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : Browser Util APIs
 *  File Name             : browser_utils.h
 *  Originated            :
 *
 *  Description           : App Engine interface header file for
 *                          Browser module utils
 *
 *******************************************************************************/

#ifndef APPENGINE_INCLUDE_BROWSER_UTILS_H_
#define APPENGINE_INCLUDE_BROWSER_UTILS_H_

STATUS BROWSER_UTILS_deleteBlazeCacheDirectory(const char *dir);
STATUS BROWSER_UTILS_getBlazeCacheDirectory(const char **dir);

#endif /* APPENGINE_INCLUDE_BROWSER_UTILS_H_ */
