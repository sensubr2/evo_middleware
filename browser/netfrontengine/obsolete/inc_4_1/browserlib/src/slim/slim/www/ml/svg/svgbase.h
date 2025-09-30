/*
	svgbase.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_BASE_H
#define SLIM_WWW_SVG_BASE_H

#include <slim/libcore.h>
#include <slim/libeagle.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_PROTECTED
#define SLIM_SVG_TRACE()  SLIM_DP(("[SVG Trace] %s:%d", __FILE__, __LINE__))
#define SLIM_SVG_TRACE_IF(exp) {if (exp) { SLIM_SVG_TRACE(); }}
#else
#define SLIM_PROTECTED static
#define SLIM_SVG_TRACE() ((void)0)
#define SLIM_SVG_TRACE_IF(exp) ((void)0)
#endif

#ifdef SLIM_CONFIG_DEBUG_USE_JOINPOINT
void slimDebugJoinpointEnterPeer(slim_int in_id, ...);
#define   SLIM_JP_ENTER(arg) slimDebugJoinpointEnterPeer arg
#else
#define   SLIM_JP_ENTER(arg)
#endif

#endif/*SLIM_CONFIG_USE_SVG*/

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_BASE_H*/
