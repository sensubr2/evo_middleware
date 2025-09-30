/*
	jsgc.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSGC_H
#define SLIM_JSGC_H

SLIM_BEGIN_C_LINKAGE

#define SLIM_JSGC_GEN_MAX (0xff)
#define SLIM_JSGC_GEN_PERMANENT (0xfe)
#define SLIM_JSGC_GEN_TEMPORARY (0xfd)


#define JSGC_CollectYoung(classe) (JSGC_Collect((classe), SLIM_JSGC_GEN_TEMPORARY))
#define JSGC_CollectAll(classe) (JSGC_Collect((classe), SLIM_JSGC_GEN_PERMANENT))

SLIM_END_C_LINKAGE

#endif
