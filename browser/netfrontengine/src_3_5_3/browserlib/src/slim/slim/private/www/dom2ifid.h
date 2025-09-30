/*
	dom2ifid.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM2IFID_H_PRIVATE
#define SLIM_DOM2IFID_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define SLIM_DOM2_IF_CSS2Properties 512
#define SLIM_DOM2_IF_CurrentStyle 513
#ifdef SLIM_CONFIG_USE_COMPUTEDSTYLE
#define SLIM_DOM2_IF_ComputedStyle 514
#define SLIM_DOM2_IF_StyleSheetList 515
#define SLIM_DOM2_IF_StyleSheet 516
#define SLIM_DOM2_IF_MediaList 517
#define SLIM_DOM2_IF_CSSStyleDeclaration 518
#else
#define SLIM_DOM2_IF_StyleSheetList 514
#define SLIM_DOM2_IF_StyleSheet 515
#define SLIM_DOM2_IF_MediaList 516
#define SLIM_DOM2_IF_CSSStyleDeclaration 517
#endif

SLIM_END_C_LINKAGE
#endif
