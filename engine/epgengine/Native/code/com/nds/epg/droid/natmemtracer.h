/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        	:  NDS Core EPG Engine
*  Task/Module Name   	:  Native part of memtrcer
*  File Name           	:  natmemtracer.h
*  Author              	:  ashwinn
*  Originated          	:  
*
*  Description         	:  Native memtracer header function declaration
*
******************************************************************************/


#ifndef _NAT_MEMTRACER_H_
#define _NAT_MEMTRACER_H_


#define NATMEMTRACER_natStartTraceMemoryLeak \
		Java_com_nds_epg_droid_MemTracer_natStartTraceMemoryLeak

#define NATMEMTRACER_natGetMemoryLeak \
		Java_com_nds_epg_droid_MemTracer_natGetMemoryLeak

#endif /* _NAT_MEMTRACER_H_ */
