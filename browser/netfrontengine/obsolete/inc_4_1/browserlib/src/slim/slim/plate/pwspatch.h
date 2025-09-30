/*
	pwspatch.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PLATE_PWSPATCH_H
#define SLIM_PLATE_PWSPATCH_H

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_PWSPATCH

/* type patch */
#define TAWSInterface TPWSInterface
#define TAWSEmbedInterface TPWSEmbedInterface

/* field patch */
#define fAWSInterface fPWSInterface
#define fAWSEmbedInterface fPWSEmbedInterface
#define fAWSInterfacePrinter fPWSInterfacePrinter
#define fAWSEmbedInterfacePrinter fPWSEmbedInterfacePrinter

/* function call patch */
#define TAWSInterface_Init TPWSInterface_Init
#define TAWSEmbedInterface_Init TPWSEmbedInterface_Init
#define TAWSWindowEventListener_Initialize TPWSWindowEventListener_Initialize
#define TAWSPaneEventListener_Initialize TPWSPaneEventListener_Initialize
#define TAWSPageInputEventListener_Initialize TPWSPageInputEventListener_Initialize
#define TAWSPageInputEventListener_SetOptionIndex TPWSPageInputEventListener_SetOptionIndex
#define TAWSPageInputEventListener_SetOptGroup TPWSPageInputEventListener_SetOptGroup
#define TAWSEmbedWindowEventListener_Initialize TPWSEmbedWindowEventListener_Initialize
#define TAWSEventListener_Finalize TPWSEventListener_Finalize
#define TAWSEventListener_OnKeyPressWithParam TPWSEventListener_OnKeyPressWithParam
#define TAWSEventListener_OnKeyReleaseWithParam TPWSEventListener_OnKeyReleaseWithParam
#define TAWSEventListener_OnMouseMoveWithParam TPWSEventListener_OnMouseMoveWithParam
#define TAWSEventListener_OnMouseDragWithParam TPWSEventListener_OnMouseDragWithParam
#define TAWSEventListener_OnMouseDownWithParam TPWSEventListener_OnMouseDownWithParam
#define TAWSEventListener_OnMouseUpWithParam TPWSEventListener_OnMouseUpWithParam
#define TAWSEventListener_OnMouseWheelWithParam TPWSEventListener_OnMouseWheelWithParam
#define TAWSEventListener_OnClickWithParam TPWSEventListener_OnClickWithParam
#define TAWSEventListener_OnDblClickWithParam TPWSEventListener_OnDblClickWithParam
#define TAWSEventListener_OnContextMenuWithParam TPWSEventListener_OnContextMenuWithParam
#define TAWSEventListener_OnPick TPWSEventListener_OnPick
#define TAWSEventListener_OnPaint TPWSEventListener_OnPaint

#endif
#endif

#endif
