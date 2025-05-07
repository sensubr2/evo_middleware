/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Windowing
*  File Name           :    ccIF.h
*  Author              :    Howard Teece
*  Creation Date       :    Mon 3 April 2006
*
*  Description         :    Closed Captioning Interface Driver
*                      :    Based on daVinci3, caVinci.
*                      :    Used to interface between the two
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   parryr  $$Date:   May 18 2007 10:02:08  $
*
******************************************************************************/

#ifndef ccIf_h_inc_
#define ccIf_h_inc_

#ifdef CAPTIONS_USE_DAVINCI
#include "daVinci.h"
#else
#include "caVinci.h"
#endif

typedef struct ccIfBridge_
{
    STATUS (*Initialise)(void );
    CCIFRET (*ConnectApplication)(void);
    CCIF_CLIENT_HANDLE (*GetClientHandle)(void);
    CCIFRET (*CreateWindow)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE, CCIF_LONG, CCIF_LONG, CCIF_LONG, CCIF_LONG, CCIF_ULONG, CCIF_ULONG, CCIF_WINDOW_HANDLE* );
    CCIFRET (*DestroyWindow)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE* );
    CCIFRET (*ShowWindow)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE );
    CCIFRET (*HideWindow)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE );
    CCIFRET (*MoveWindow)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE, CCIF_LONG, CCIF_LONG, CCIF_LONG, CCIF_LONG);
    CCIFRET (*GetFirstWindow)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE* );
    CCIFRET (*GetNextWindow)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE , CCIF_WINDOW_HANDLE* );
    CCIFRET (*SetZOrder)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE, CCIF_WINDOW_HANDLE, CCIF_Z_ORDER_HANDLE );
    CCIFRET (*BeginPaint)(CCIF_CLIENT_HANDLE, CCIF_WINDOW_HANDLE, CCIF_CANVAS_HANDLE *, CCIF_LONG*, CCIF_LONG*, CCIF_LONG*, CCIF_LONG* );
    CCIFRET (*EndPaint)(CCIF_CLIENT_HANDLE, CCIF_CANVAS_HANDLE );
    CCIFRET (*BlitPaletteImageData2D)(CCIF_CLIENT_HANDLE, CCIF_CANVAS_HANDLE, CCIF_LONG, CCIF_LONG, CCIF_LONG, CCIF_LONG, CCIF_UBYTE*, CCIF_ULONG, CCIF_ULONG, CCIF_ULONG, CCIF_ULONG, CCIF_ULONG );
    CCIFRET (*SetPaletteRange)(CCIF_CLIENT_HANDLE, CCIF_LONG, CCIF_LONG, CCIF_ULONG *, CCIF_ULONG * );
    CCIFRET (*GetPaletteRange)(CCIF_CLIENT_HANDLE, CCIF_LONG, CCIF_LONG, CCIF_ULONG * );
    CCIFRET (*BeginUpdate)(CCIF_CLIENT_HANDLE);
    CCIFRET (*FinishUpdate)(CCIF_CLIENT_HANDLE);
    BOOLEAN (*FullDraw)(void);
} CCIF_BRIDGE;


extern void CoreDebug(const char *, ...);

#ifdef CCIF_DEBUG

typedef const char * CCIF_DEBUG_TYPE;
#define CCIF_DEBUG_STR "%s"

#define CCIF_INITIALISE "Initialise"
#define CCIF_CONNECT_APPLICATION "Connect Application"
#define CCIF_GET_CLIENT_HANDLE "Get Client Handle"

#undef CCIF_GET_CLIENT_HANDLE
#define CCIF_GET_CLIENT_HANDLE NULL

#define CCIF_CREATE_WINDOW "Create Window"
#define CCIF_DESTROY_WINDOW "Destroy Window"
#define CCIF_SHOW_WINDOW "Show Window"
#define CCIF_HIDE_WINDOW "Hide Window"
#define CCIF_MOVE_WINDOW "Move Window"
#define CCIF_GET_FIRST_WINDOW "Get First Window"
#define CCIF_GET_NEXT_WINDOW "Get Next Window"
#define CCIF_SET_Z_ORDER "Set Z Order"

#define CCIF_BEGIN_PAINT "Begin Paint"
#undef CCIF_BEGIN_PAINT
#define CCIF_BEGIN_PAINT NULL

#define CCIF_END_PAINT "End Paint"
#undef CCIF_END_PAINT
#define CCIF_END_PAINT NULL

#define CCIF_BLIT_PALETTE_IMAGE_DATA_2D "Blit Palette Image Data 2D"
#define CCIF_SET_PALETTE_RANGE "Set Palette Range"
#define CCIF_GET_PALETTE_RANGE "Get Palette Range"

#define CCIF_FULL_DRAW "Full Draw"
#define CCIF_BEGIN_UPDATE "Begin Update"
#define CCIF_FINISH_UPDATE "Finish Update"

#else

#define CCIF_INITIALISE
#define CCIF_CONNECT_APPLICATION
#define CCIF_GET_CLIENT_HANDLE
#define CCIF_CREATE_WINDOW
#define CCIF_DESTROY_WINDOW
#define CCIF_SHOW_WINDOW
#define CCIF_HIDE_WINDOW
#define CCIF_MOVE_WINDOW
#define CCIF_GET_FIRST_WINDOW
#define CCIF_GET_NEXT_WINDOW
#define CCIF_SET_Z_ORDER
#define CCIF_BEGIN_PAINT
#define CCIF_END_PAINT
#define CCIF_BLIT_PALETTE_IMAGE_DATA_2D
#define CCIF_SET_PALETTE_RANGE
#define CCIF_GET_PALETTE_RANGE
#define CCIF_FULL_DRAW
#define CCIF_BEGIN_UPDATE
#define CCIF_FINISH_UPDATE

#endif

extern CCIF_BRIDGE* GetCCIfBridge(
#ifdef CCIF_DEBUG
    CCIF_DEBUG_TYPE debug 
#endif    
    );

typedef CCIF_ULONG CCIF_ARGB;

#endif /* ccIf_h_inc_ */



