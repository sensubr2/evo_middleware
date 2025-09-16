/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XtvfsFormat.c : Format exec utility

  ===========================================================================

  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stdio.h>
/* project include files */
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvhd.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("XtvfsFormat.c", XFS)
typedef enum _VOLUME_TYPE{
	VOLUME_ERROR,
	VOLUME_DISC,
	VOLUME_FOUR_K_DISC,
	VOLUME_PARTITION,
	VOLUME_FOUR_K_PARTITION
} VOLUME_TYPE;

typedef enum _HIDE_PARAM{
	NOT_USED,
	HIDE_PARTITION,
	UNHIDE_PARTITION	
} HIDE_PARAM;


typedef struct FORMATPARAMS{
	VOLUME_TYPE volume_type;	
	int 		is_invisible;
	int			hide;

} formatParams;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static formatParams CheckAnalizeParams(int argc, char* argv[]);

/*---------------------------------------------------------------------------*/

int main(int argc, char* argv[])
{
	int idx ; 
	XTVFSSTATUS	stat = XTVFS_ERROR;
	int PpartInfoBagHandle;
	formatParams format_params;
	int bagAllocated = FALSE; 
	int 			alignSize;
	XDEBUG_DEFINE_FUNC(main);

	XDEBUG_LOW_REPORT_0(0u,"Enter: ");
	for (idx = 0 ; idx < argc; ++idx) {
		XDEBUG_LOW_REPORT_2(0u,"Command line parameter %d is: %s",idx,argv[idx]);
	}

	format_params = CheckAnalizeParams(argc, argv);
	XERR_GO(VOLUME_ERROR != format_params.volume_type);

	stat = XTVFS_InitOnly();
	XERR_GO(XTVFS_SUCCEED == stat); 	
	
	stat = XTVFS_CreatePpartInfoBag("A:", &PpartInfoBagHandle);
	XERR_GO(XTVFS_SUCCEED == stat);
		
	if ((VOLUME_PARTITION == format_params.volume_type) || (VOLUME_FOUR_K_PARTITION == format_params.volume_type)){	
		stat = XTVFS_BindInfoSetManageVolumeAsPartition(PpartInfoBagHandle);
		XERR_GO(XTVFS_SUCCEED == stat); 
	}

	if ((VOLUME_FOUR_K_PARTITION == format_params.volume_type) || ( VOLUME_FOUR_K_DISC == format_params.volume_type) ) {
		stat = XTVFS_SetPpartInfoFourKPartitionLayout(PpartInfoBagHandle);
		XERR_GO(XTVFS_SUCCEED == stat); 
	}

	stat = XTVFS_SetPpartInfoInvisible(PpartInfoBagHandle, format_params.is_invisible);
	XERR_GO(XTVFS_SUCCEED == stat); 

	stat = XTVFS_Bind ("", argv[1], "A:", PpartInfoBagHandle);
	XERR_GO(XTVFS_SUCCEED == stat); 

	/*make XTVFS invisible for PC without loosing the recordings on existing HDD. */
	if(format_params.hide != NOT_USED){
		if(format_params.hide == HIDE_PARTITION){
			stat = XTVFS_SetPartitionVisibility("A:", XFALSE);
		}
		else{
			stat = XTVFS_SetPartitionVisibility("A:", XTRUE);
		}
		XERR_GO(XTVFS_SUCCEED == stat);			
	}
	else
	{
		stat = XTVFS_FormatEx("A:",PpartInfoBagHandle);
		XERR_GO(XTVFS_SUCCEED == stat);
	}

	stat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle);
	XERR_GO(XTVFS_SUCCEED == stat); 
	bagAllocated = FALSE ; 

	if(format_params.hide == NOT_USED){
		stat = 	XTVFS_GetFormattedDiskAlignSize("A:", &alignSize);
		if (!stat) {
			if (alignSize == 4096) {
				printf("drive was formatted using 4k bytes per sector layout\n");
			}
			else {
				printf("drive was formatted using 512 bytes per sector layout\n");
			}
		}
		else {
			printf("XTVFS_GetFormattedDiskAlignSize stat = %d\n", stat);
		}
	}
	
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if ( TRUE == bagAllocated ) {
		stat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle);
		XERR_GO(XTVFS_SUCCEED == stat); 
	}

	if (stat) {
		printf("%s failed, stat = %d\n", argv[0], stat);
	}
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat = 0x%x",stat) ;
	return stat;
}

static formatParams CheckAnalizeParams(int argc, char* argv[])
/*!<
\Description: Check and analyze format parameters
  \Parameters: 
      \- argc : 
      \- argv[] : 
      \- is_invisible:out: 0 - visible for Win, 1 - invisible
  \Returns: Type of Volume to format or error
\*---------------------------------------------------------------------------*/
{
	formatParams format_params;
	XDEBUG_DEFINE_FUNC(CheckAnalizeParams); 

	if (3 > argc) {
		printf("Usage: xtvfsFormat [partition name] [p|d|p4k|d4k] [invis]"); 
		XERR_RAISE(format_params.volume_type,VOLUME_ERROR);
	}

	if (!strcmp(argv[2],"d4k")) {
		format_params.volume_type = VOLUME_FOUR_K_DISC ; 
		printf("Formatting 4k layout disk\n");
	}
	
	if (!strcmp(argv[2],"p4k")) {
		format_params.volume_type = VOLUME_FOUR_K_PARTITION ; 
		printf("Formatting 4k layout partition\n");
	}
	if(!strcmp(argv[2], "p")){
		format_params.volume_type = VOLUME_PARTITION;
		printf("Formatting partition\n");
	}
	if(!strcmp(argv[2], "d")){
		format_params.volume_type = VOLUME_DISC;
		printf("Formatting disk\n");
	}
	if (argc > 3) {
		format_params.is_invisible = !strcmp(argv[3], "invis");
		if(!strcmp(argv[3], "hide")){
			format_params.hide = HIDE_PARTITION; 
		}else if(!strcmp(argv[3], "unhide")){
				format_params.hide = UNHIDE_PARTITION;
			}else {
				format_params.hide = NOT_USED;
			}
	}
	else 
		{
			format_params.is_invisible = 0;
			format_params.hide = 0;
		}
	printf("isInvisible = %d hide = %d\n", format_params.is_invisible, format_params.hide);
		
XDEBUG_EXIT_POINT
	return format_params;
}
