/*
	slim_css_resolve.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/cssp.h>

SLIM_PRIVATE SLIM_ROM TCSSParsePropValProc cSlim_CSSParser_ParsePropValProc[SLIM_TOKEN_CSSP_TOKENS] = {
	TCSSParser_ParsePropBackground, /* background */
	slim_nil, /* background-attachment */
	slim_nil, /* background-color */
	slim_nil, /* background-image */
	TCSSParser_ParsePropBackgroundPosition, /* background-position */
	slim_nil, /* background-repeat */
	TCSSParser_ParsePropBorder, /* border */
	TCSSParser_ParsePropBorderBottom, /* border-bottom */
	slim_nil, /* border-bottom-width */
	TCSSParser_ParsePropBorderColor, /* border-color */
	TCSSParser_ParsePropBorderLeft, /* border-left */
	slim_nil, /* border-left-width */
	TCSSParser_ParsePropBorderRight, /* border-right */
	slim_nil, /* border-right-width */
	TCSSParser_ParsePropBorderStyle, /* border-style */
	TCSSParser_ParsePropBorderTop, /* border-top */
	slim_nil, /* border-top-width */
	TCSSParser_ParsePropBorderWidth, /* border-width */
	slim_nil, /* color */
	TCSSParser_ParsePropFont, /* font */
	TCSSParser_ParsePropFontFamily, /* font-family */
	slim_nil, /* font-size */
	slim_nil, /* font-style */
	slim_nil, /* font-variant */
	slim_nil, /* font-weight */
	slim_nil, /* height */
	TCSSParser_ParsePropListStyle, /* list-style */
	slim_nil, /* list-style-image */
	slim_nil, /* list-style-position */
	slim_nil, /* list-style-type */
	TCSSParser_ParsePropMargin, /* margin */
	slim_nil, /* margin-bottom */
	slim_nil, /* margin-left */
	slim_nil, /* margin-right */
	slim_nil, /* margin-top */
	TCSSParser_ParsePropPadding, /* padding */
	slim_nil, /* padding-bottom */
	slim_nil, /* padding-left */
	slim_nil, /* padding-right */
	slim_nil, /* padding-top */
	slim_nil, /* text-align */
	TCSSParser_ParsePropTextDecoration, /* text-decoration */
	slim_nil, /* text-indent */
	slim_nil, /* text-transform */
	slim_nil, /* vertical-align */
	slim_nil, /* white-space */
	slim_nil, /* width */
	slim_nil, /* display */
	slim_nil, /* clear */
	slim_nil, /* float */
	slim_nil, /* letter-spacing */
	slim_nil, /* line-height */
	slim_nil, /* word-spacing */
	slim_nil, /* border-bottom-color */
	slim_nil, /* border-bottom-style */
	slim_nil, /* border-left-color */
	slim_nil, /* border-left-style */
	slim_nil, /* border-right-color */
	slim_nil, /* border-right-style */
	slim_nil, /* border-top-color */
	slim_nil, /* border-top-style */
	slim_nil, /* font-size-adjust */
	slim_nil, /* font-stretch */
	slim_nil, /* overflow-style */
	slim_nil, /* marquee-style */
	slim_nil, /* marquee-play-count */
	slim_nil, /* marquee-direction */
	slim_nil, /* marquee-speed */
	slim_nil, /* -wap-marquee-style */
	slim_nil, /* -wap-marquee-loop */
	slim_nil, /* -wap-marquee-dir */
	slim_nil, /* -wap-marquee-speed */
	TCSSParser_ParsePropWapAccesskey, /* -wap-accesskey */
	slim_nil, /* -wap-input-format */
	slim_nil, /* -wap-input-required */
#ifdef SLIM_CONFIG_CSS_EXTENSION_BROADCAST
	slim_nil, /* used_key_list */
	slim_nil, /* resolution */
	slim_nil, /* resolution_width */
	slim_nil, /* resolution_height */
#endif /* SLIM_CONFIG_CSS_EXTENSION_BROADCAST */
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	slim_nil, /* bottom */
	TCSSParser_ParsePropClip, /* clip */
	slim_nil, /* left */
	TCSSParser_ParsePropOverflow, /* overflow */
	slim_nil, /* position */
	slim_nil, /* right */
	slim_nil, /* top */
	slim_nil, /* visibility */
	slim_nil, /* z-index */
#endif /* SLIM_CONFIG_CSS_LEVEL_1_POSITIONING */
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	slim_nil, /* border-collapse */
	TCSSParser_ParsePropBorderSpacing, /* border-spacing */
	slim_nil, /* caption-side */
	slim_nil, /* direction */
	slim_nil, /* empty-cells */
	slim_nil, /* marker-offset */
	slim_nil, /* max-height */
	slim_nil, /* max-width */
	slim_nil, /* min-height */
	slim_nil, /* min-width */
	TCSSParser_ParsePropQuotes, /* quotes */
	slim_nil, /* table-layout */
	TCSSParser_ParsePropTextShadow, /* text-shadow */
	slim_nil, /* unicode-bidi */
	TCSSParser_ParsePropCursor, /* cursor */
	TCSSParser_ParsePropOutline, /* outline */
	slim_nil, /* outline-color */
	slim_nil, /* outline-style */
	slim_nil, /* outline-width */
	TCSSParser_ParsePropMarks, /* marks */
	slim_nil, /* orphans */
	slim_nil, /* page */
	slim_nil, /* page-break-after */
	slim_nil, /* page-break-before */
	slim_nil, /* page-break-inside */
	TCSSParser_ParsePropSize, /* size */
	slim_nil, /* widows */
	TCSSParser_ParsePropContent, /* content */
	TCSSParser_ParsePropCounterIncrement, /* counter-increment */
	TCSSParser_ParsePropCounterReset, /* counter-reset */
#endif /* SLIM_CONFIG_CSS_LEVEL_2 */
#ifdef SLIM_CONFIG_CSS_LEVEL_2_WITH_AURAL
	TCSSParser_ParsePropAzimuth, /* azimuth */
	TCSSParser_ParsePropCue, /* cue */
	slim_nil, /* cue-after */
	slim_nil, /* cue-before */
	slim_nil, /* elevation */
	TCSSParser_ParsePropPause, /* pause */
	slim_nil, /* pause-after */
	slim_nil, /* pause-before */
	slim_nil, /* pitch */
	slim_nil, /* pitch-range */
	TCSSParser_ParsePropPlayDuring, /* play-during */
	slim_nil, /* richness */
	slim_nil, /* speak */
	slim_nil, /* speak-header */
	slim_nil, /* speak-numeral */
	slim_nil, /* speak-punctuation */
	slim_nil, /* speech-rate */
	slim_nil, /* stress */
	TCSSParser_ParsePropVoiceFamily, /* voice-family */
	slim_nil, /* volume */
#endif /* SLIM_CONFIG_CSS_LEVEL_2_WITH_AURAL */
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	slim_nil, /* box-sizing */
	slim_nil, /* overflow-x */
	slim_nil, /* overflow-y */
	slim_nil, /* outline-offset */
#endif /* SLIM_CONFIG_CSS_LEVEL_3 */
#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY
	slim_nil, /* opacity */
#endif /* SLIM_CONFIG_CSS_LEVEL_3_OPACITY */
#ifdef SLIM_CONFIG_CSS_NAV
	TCSSParser_ParsePropNavUp, /* nav-up */
	TCSSParser_ParsePropNavDown, /* nav-down */
	TCSSParser_ParsePropNavLeft, /* nav-left */
	TCSSParser_ParsePropNavRight, /* nav-right */
#endif /* SLIM_CONFIG_CSS_NAV */
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	slim_nil,  /* input-format */
#endif /* SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT */	

};

void
CSSParser_SetParsePropValProcTable(TCSSParserClass *in_class)
{
	in_class->fParsePropValProcTable = (TCSSParsePropValProc *)cSlim_CSSParser_ParsePropValProc;
}
