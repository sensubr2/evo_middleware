/*
	slim_bondi_jsresolve.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_bondi_jsresolve.c
 */
#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widgetjsglue.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>
#ifdef SLIM_CONFIG_LOOM
#include <slim/private/widget/widgetplayer/bondi/loom_vocab_bindiobjid.h>
#endif /* SLIM_CONFIG_LOOM */

SLIM_ROM TJSCCodeInfo cSlim_JSCCodeInfo_GenericError =
{
#ifdef SLIM_CONFIG_LOOM
	LOOM_VCNAM_BINDIOBJID_GenericError,
#else /* start !SLIM_CONFIG_LOOM */
	SLIM_T("GenericError"),
#endif /* end !SLIM_CONFIG_LOOM */
	TJSGlobalObject_GenericError,
	0,
	slim_nil
#ifdef SLIM_CONFIG_LOOM
	,
	nivFJSCustomCCode__construct__ProcArray,
	nivFJSCustomCCode__construct__ProcArray
#endif /* SLIM_CONFIG_LOOM */
};

SLIM_ROM TJSCCodeInfo cSlim_JSCCodeInfo_DeviceAPIError =
{
#ifdef SLIM_CONFIG_LOOM
	LOOM_VCNAM_BINDIOBJID_DeviceAPIError,
#else /* start !SLIM_CONFIG_LOOM */
	SLIM_T("DeviceAPIError"),
#endif /* end !SLIM_CONFIG_LOOM */
	TJSGlobalObject_DeviceAPIError,
	0,
	slim_nil
#ifdef SLIM_CONFIG_LOOM
	,
	nivFJSCustomCCode__construct__ProcArray,
	nivFJSCustomCCode__construct__ProcArray
#endif /* SLIM_CONFIG_LOOM */
};

SLIM_ROM TJSCCodeInfo cSlim_JSCCodeInfo_SecurityError =
{
#ifdef SLIM_CONFIG_LOOM
	LOOM_VCNAM_BINDIOBJID_SecurityError,
#else /* start !SLIM_CONFIG_LOOM */
	SLIM_T("SecurityError"),
#endif /* end !SLIM_CONFIG_LOOM */
	TJSGlobalObject_SecurityError,
	0,
	slim_nil
#ifdef SLIM_CONFIG_LOOM
	,
	nivFJSCustomCCode__construct__ProcArray,
	nivFJSCustomCCode__construct__ProcArray
#endif /* SLIM_CONFIG_LOOM */
};

#ifdef SLIM_CONFIG_USE_BONDI_GALLERY

SLIM_ROM TJSCCodeInfo cSlim_JSCCodeInfo_GalleryError =
{
#ifdef SLIM_CONFIG_LOOM
	LOOM_VCNAM_BINDIOBJID_GalleryError,
#else /* start !SLIM_CONFIG_LOOM */
	SLIM_T("GalleryError"),
#endif /* end !SLIM_CONFIG_LOOM */
	TJSGlobalObject_GalleryError,
	0,
	slim_nil
#ifdef SLIM_CONFIG_LOOM
	,
	nivFJSCustomCCode__construct__ProcArray,
	nivFJSCustomCCode__construct__ProcArray
#endif /* SLIM_CONFIG_LOOM */
};

#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */

#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION

SLIM_ROM TJSCCodeInfo cSlim_JSCCodeInfo_PositionError =
{
#ifdef SLIM_CONFIG_LOOM
	LOOM_VCNAM_BINDIOBJID_PositionError,
#else /* start !SLIM_CONFIG_LOOM */
	SLIM_T("PositionError"),
#endif /* end !SLIM_CONFIG_LOOM */
	TJSGlobalObject_PositionError,
	0,
	slim_nil
#ifdef SLIM_CONFIG_LOOM
	,
	nivFJSCustomCCode__construct__ProcArray,
	nivFJSCustomCCode__construct__ProcArray
#endif /* SLIM_CONFIG_LOOM */
};

#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */

void
WidgetJSBondi_InitializeClassTables(TWidgetJSBondiClass *in_class)
{
	in_class->fJSBondiObjectClass.fJSWidgetObject_BindFunction = slim_nil;
	in_class->fJSBondiObjectClass.fJSWidgetObject_Size_BindFunction = 0;

	in_class->fJSCCodeInfo_GenericError = (TJSCCodeInfo *)&cSlim_JSCCodeInfo_GenericError;
	in_class->fJSCCodeInfo_DeviceAPIError = (TJSCCodeInfo *)&cSlim_JSCCodeInfo_DeviceAPIError;
	in_class->fJSCCodeInfo_SecurityError = (TJSCCodeInfo *)&cSlim_JSCCodeInfo_SecurityError;
#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
	in_class->fJSCCodeInfo_GalleryError = (TJSCCodeInfo *)&cSlim_JSCCodeInfo_GalleryError;
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */
#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
	in_class->fJSCCodeInfo_PositionError = (TJSCCodeInfo *)&cSlim_JSCCodeInfo_PositionError;
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
}

void
WidgetJSBondi_FinalizeClassTables(TWidgetJSBondiClass *in_class)
{
}

#else /* SLIM_CONFIG_USE_BONDI */
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI */
