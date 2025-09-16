/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: xquota.h $    $Revision: 4 $
  VSS last change:    $Author: Rnimrod $    $Date: 6/03/04 7:22p $    $Modtime: 6/03/04 7:18p $
  
\*****************************************************************************/


#ifndef XQUOTA_PROJ_CONFIG_H
#define XQUOTA_PROJ_CONFIG_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xquota_config.h"

#ifdef XTVSER_CONFIG_QUOTA_DVRLITE

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_2
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_2 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite2 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	2000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	7000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_2 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_8
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_8 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite8 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	7000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	14000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_8 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_16
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_16 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite16 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	14000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	28000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_16 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_32
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_32 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite32 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	28000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	56000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_32 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_64
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_64 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite64 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	56000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	80000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_64 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};



#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_80
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_80 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite80 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	80000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	160000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_80 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_160
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_160 0
#endif


struct _XQUOTA_SETUP_DEV MorConfigDVRLite160 = 
{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	160000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	250000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)(XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_160 * 957031.25)			
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_250
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_250 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite250 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	250000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	320000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_250 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/			
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_320
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_320 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite320 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	320000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	500000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_320 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_500
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_500 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite500 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	500000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	750000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_500 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_750
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_750 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite750 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	750000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	1024000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_750 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_1024
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_1024 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite1024 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	1024000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	1536000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_1024  * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_1536
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_1536 0
#endif

struct _XQUOTA_SETUP_DEV MorConfigDVRLite1536 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	1536000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	2048000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_1536 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

#ifndef XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_2048
#define XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_2048 0
#endif


struct _XQUOTA_SETUP_DEV MorConfigDVRLite2048 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	2048000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	2199000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_2048 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};

XQUOTA_SETUP_DEV *XquotaConfig[] = {
	&MorConfigDVRLite2,
	&MorConfigDVRLite8,
	&MorConfigDVRLite16,
	&MorConfigDVRLite32,
        &MorConfigDVRLite64,
	&MorConfigDVRLite80,
	&MorConfigDVRLite160,
	&MorConfigDVRLite250,
	&MorConfigDVRLite320,
	&MorConfigDVRLite500,
	&MorConfigDVRLite750,
	&MorConfigDVRLite1024,
	&MorConfigDVRLite1536,
	&MorConfigDVRLite2048
};

XQUOTA_SetDiskQuotas_CB XquotaSetDiskQuotasCb = XNULL;

#else

/* by default XTVFS hidden space schema is used. If you want to define internal
disk on your own remove this define */

#if !defined XQUOTA_INTERNAL_SPECIFIED_QUOTA_USER && !defined XQUOTA_INTERNAL_SPECIFIED_QUOTA_NETWORK
/*sivakrishnal - In eHDD, we wll have both internal and external disks*/
#ifndef XTVSER_FEATURE_HDD_EXTENDER
#ifndef XTVSER_DISABLE_XTVFS

#define XQUOTA_USE_XTVFS_HIDDEN
#endif

#endif /* XTVSER_FEATURE_HDD_EXTENDER */

XQUOTA_SETUP_DEV *XquotaConfig []= {XNULL};
#endif /* XQUOTA_INTERNAL_SPECIFIED_QUOTA_USER */

#endif

/*sivakrishnal - New quota config for eHDD*/
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_2
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_2 0
#endif
	

struct _XQUOTA_SETUP_DEV MorExtHddConfig2 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	2000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	8000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	
	XNULL,
	
	{
	
		{	
	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
    		(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_2 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
		   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
	
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
    	}
	
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_8
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_8 0
#endif
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig8 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	8000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	80000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_8 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
	
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_80
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_80 0
#endif
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig80 = {
	
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	80000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	160000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,	
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_80 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_160
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_160 0
#endif
	
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig160 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
    160000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	250000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)(XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_160 * 957031.25)			
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			   mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
	
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
    		XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_250
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_250 0
#endif
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig250 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	250000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	320000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_250 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
	   	   mutiplying by 0.98 since 2% are needed for the data partition)*/			
		},
	
		{	
			XQUOTA_ID_USER,
	   		XQUOTA_SETUP_SIZE_REMAIN,
    		XQUOTA_USE_ALL_REMAINING_SPACE
    	}
	}
	
};
	
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_320
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_320 0
#endif
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig320 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	320000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	500000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_320 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
	
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_500
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_500 0
#endif
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig500 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	500000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	750000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_500 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
	
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_750
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_750 0
#endif
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig750 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	750000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	1024000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_750 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/

		},
	
		{	
	
			XQUOTA_ID_USER,
	
			XQUOTA_SETUP_SIZE_REMAIN,
	
			XQUOTA_USE_ALL_REMAINING_SPACE
	
		}
	
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_1024
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_1024 0
#endif
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig1024 = 	{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	1024000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	1536000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_1024  * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
	
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_1536
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_1536 0
#endif

	
struct _XQUOTA_SETUP_DEV MorExtHddConfig1536 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	1536000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	2048000000,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_1536 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},
		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
    		XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
	
};
	
	
#ifndef XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_2048
#define XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_2048 0
#endif
	
	
	
struct _XQUOTA_SETUP_DEV MorExtHddConfig2048 = {
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
	2048000000,		/* minimum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	2199000000UL,		/* maximum size of disk in marketing Kb (i.e - 1 Gb =1000^3 bytes) */
	0,
	2,
	XNULL,
	
	{
		{	
			XQUOTA_ID_NETWORK,
			XQUOTA_SETUP_SIZE_KB,
			(XULONG)XTVSER_EXT_HDD_CONFIG_NETWORK_QUOTA_2048 * 957031.25
			/*(957031.25= (1000000000 / 1024 )* 0.98. dividing by 1024 in order to get it in real Kb,
			mutiplying by 0.98 since 2% are needed for the data partition)*/
		},

		{	
			XQUOTA_ID_USER,
			XQUOTA_SETUP_SIZE_REMAIN,
			XQUOTA_USE_ALL_REMAINING_SPACE
		}
	}
};
	
	
XQUOTA_SETUP_DEV *XquotaConfigExtHDD []= {
	&MorExtHddConfig2,
	&MorExtHddConfig8,
	&MorExtHddConfig80,
	&MorExtHddConfig160,	
	&MorExtHddConfig250,		
	&MorExtHddConfig320,
	&MorExtHddConfig500,
	&MorExtHddConfig750,
	&MorExtHddConfig1024,
	&MorExtHddConfig1536,
	&MorExtHddConfig2048
};
	
	
#endif


#endif

