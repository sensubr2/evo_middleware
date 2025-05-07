#include "stdafx.h"

#define __wtypes_h__

extern "C"{
#include "daVinciAPI.h"
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"

}


/*
int32_t daVinci3_SetBrushColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                          hDavinciCanvas canvas, uint32_t argb);
										  */
//typedef unsigned int int32_t;
BMOCK_FUNCTION(int32_t, daVinci3_SetBrushColorARGB, 3, (IN(WINDOW_MANAGER_CLIENT_ID, clientID), 
			                                            IN_PTR(hDavinciCanvas, canvas), 
														IN(uint32_t, argb)));


/*
int32_t daVinci3_FillRect ( WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height )
*/
BMOCK_FUNCTION(int32_t,daVinci3_FillRect,6, (IN(WINDOW_MANAGER_CLIENT_ID, clientID), 
			                                 IN_PTR(hDavinciCanvas, canvas), 
											 IN(int32_t,x),
											 IN(int32_t,y),
											 IN(int32_t,width),
											 IN(int32_t,height)));


//int32_t daVinci3_SetLineWidth(WINDOW_MANAGER_CLIENT_ID clientID,
//                                     hDavinciCanvas canvas, int32_t width);
BMOCK_FUNCTION(int32_t, daVinci3_SetLineWidth,3,(IN(WINDOW_MANAGER_CLIENT_ID, clientID),
												IN_PTR(hDavinciCanvas, canvas),
												IN(int32_t, width)));

//int32_t daVinci3_SetGraphicColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
//                                            hDavinciCanvas canvas, uint32_t argb);
BMOCK_FUNCTION(int32_t, daVinci3_SetGraphicColorARGB,3,(IN(WINDOW_MANAGER_CLIENT_ID, clientID),
												IN_PTR(hDavinciCanvas, canvas),
												IN(uint32_t, argb)));


/* int32_t daVinci3_DrawRect(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height ) */
BMOCK_FUNCTION(int32_t,daVinci3_DrawRect,6, (IN(WINDOW_MANAGER_CLIENT_ID, clientID), 
			                                 IN_PTR(hDavinciCanvas, canvas), 
											 IN(int32_t,x),
											 IN(int32_t,y),
											 IN(int32_t,width),
											 IN(int32_t,height)));

/* LGDavinciFont *LGFindFont(CORE_FONT *cf, int pointsize) */
//BMOCK_FUNCTION(LGDavinciFont *,LGFindFont,2, (IN_PTR(CORE_FONT*, cf),
//											IN(int,pointsize)));

BMOCK_FUNCTION(uint16_t *,LGExpandText,1, (RAW_MEM(IN,const UBYTE*, s,10)));

// BMOCK_FUNCTION(OSDOBJ *, LGGetObject,1, (IN(USHORT, type)));






/* OBJECT.c MOCKS */
// STATUS InitGUI(void)
//BMOCK_FUNCTION(STATUS,InitGUI,0);

//STATUS CreateListObjExtension(TAG tag, STATUS (*Callback)(TAG obj, ULONG msg, void *payload))
//BMOCK_FUNCTION(STATUS, CreateListObjExtension, 

