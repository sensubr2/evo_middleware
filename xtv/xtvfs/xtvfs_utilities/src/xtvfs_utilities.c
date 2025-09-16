/*****************************************************************************\
  Copyright (C) 2010  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

   	Project:	XTV
	Module:		XTVFS UTILITIES
    File:       xtvfs_utilities.c
 
  Description: front-end for XTVFS utilities 

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "device_access_test_support.h"
#include "xtvfsapi.h"
#include "xtvfs_xdebug.h"
#include "xtvdisk.h"
#define NO_DEVICES

#include "../../test/cunit/inc/test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_utilities.c", XFS)

/*** commands help string ***/

#define NO_HELP "No help for this command\n\n"

#define VERSION_HELP "Display xtvfs_utils version\n\n"

#define LSCOMMANDS_HELP \
	"Display all xtvfs_utils lscommands\n" \
	"for more information run xtvfs_utils <command_name> -help\n\n" \

#define IDENT_HELP \
	"\nPurpose:\n" \
	"\t  Display device attributes.\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils ident <device_locator>\n" \
	"\nArgument:\n" \
	"\t- <device_locator> - String that identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t                     In this command device_locator can be only a whole physical device (not a partition).\n" \
	"\nOutput:\n" \
	"\tDisk attributes details i.e. serial number, model, ATA supported, capabilities and etc.\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils ident /dev/sda\n" \
	"\tSome of the details:\n" \
	"\t\t\"Model: WDC WD3200BEVT-63ZCT0\"\n" \
	"\t\t\"Seriel number: WD-WX10A79Z0058\"\n" \
	"\t\t\"ATA supported: 8\"\n" \
	"\t\t\"SMART self-test is supported\"\n" \
	"\t\t\"SCT long access is supported\"\n" \
	"\t\t\"SCT error recovery control is supported\"\n" \

#define MKBADSEC_HELP \
	"\nPurpose:\n" \
	"\t  Create bad sectors at a given region. \n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils  mkbadsector <region_locator> [-all | -percentage per  [-max howmany] | -interval interval -max howmany] [echoonly]\n" \
	"\nArgument:\n" \
	"\t  <region_locator> - String of the form device_locator:area_type[:path][:offset:{num_sectors|END_AREA}]\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda , /dev/sda1.\n" \
	"\t\t - area_type is one of the possible area types.\n" \
	"\t\t  (See below for detailed description of each area type).\n" \
	"\t\t - path is the full path of the requested directory/file .it must be specified if and only if the area type is PATH.\n" \
	"\t\t - offset and {num_sectors|END_AREA} specify a restricted range within the area. If not specified, the entire area is considered.\n" \
	"\t\t  (See below for address remarks).\n" \
	"\nOptions:\n" \
	"\t  -all - 	   Set the whole region with bad sectors. Required in the case the region_locator \n" \
	"\t                is more than one sector. \n" \
	"\t  -percentage - A single bad sector will be created at the sector whose position is at the given percentage \n" \
	"\t                of the entire region. For more bad sectors add - max option.\n" \
	"\t  -interval -   First bad sector will be created at the region first offset. then, bad sectors will be created \n" \
	"\t                within the region with spaces between them of (interval + 1). Option - max must be set too.\n" \
	"\t  - max - 	   Indicates the maximal number of bad sectors that will be created. \n" \
	"\t                Required in case -interval is set and optional in case -percentage is set. \n" \
	"\t  - echo-only - Does not create bad sectors, but prints messages for the location of the requested bad sectors.\n" \
	"\nOutput:\n" \
	"\tFor every bad sector created, the following message shall be issued:\n" \
	"\t\"Bad sector was created: area = <area_type>, area offset = <offset>, lba = <lba>\"\n\n" \
	"\tIf \"echo-only\" option was set, the following message shall be issued:\n" \
	"\t\"Echo only was set (bad sector was not actually created): area = <area_type>, area offset = <offset>, lba = <lba>\"\n\n" \
	"\tIf an operation to create bad sector at a specific location has failed, the following message shall be issued:\n" \
	"\t\"Failed to create bad sector: area = <area_type>, area offset = <offset>, lba = <lba>\"\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils  mkbadsector /dev/sda:DEV:0:1\n" \
	"\tCreate a single bad sector in sector 0 (the MBR) of /dev/sda:\n" \
	"\t\t\"Bad sector was created: area = DEV, area offset = 0, lba = 0\"\n\n" \
	"\t>> xtvfs_utils mkbadsector /dev/sda1:PATH:/STREAM.STR -percentage 2\n" \
	"\tCreate a single bad sector at a position that is located at 2 percents of the file:\n" \
	"\t\t\"Bad sector was created: area = PATH:/STREAM.STR, area offset = 20, lba = 19544394\"\n\n" \
	"\t>> xtvfs_utils mkbadsector /dev/sda1:RDIR1:10:3 -all\n" \
	"\tCreate bad sector in the 11th - 13th sectors of the root directory. -all is required because more than 1 sector is created:\n" \
	"\t\t\"Bad sector was created: area = RDIR1, area offset = 10, lba = 19544394\"\n" \
	"\t\t\"Bad sector was created: area = RDIR1, area offset = 11, lba = 19544395\"\n" \
	"\t\t\"Bad sector was created: area = RDIR1, area offset = 12, lba = 19544396\"\n\n" \
	"\t>> xtvfs_utils mkbadsector /dev/sda1:PATH:/R1/STREAM.STR -interval 10000 -max 10\n" \
	"\tCreate bad sectors every 10000 sectors in the mentioned file but not more than 10 bad sectors total:\n" \
	"\t\t\"Bad sector was created: area = PATH:/R1/STREAM.STR, area offset = 0, lba = 19000000\"\n" \
	"\t\t\"Bad sector was created: area = PATH:/R1/STREAM.STR, area offset = 100001, lba = 19100001\"\n" \
	"\t\t\"Bad sector was created: area = PATH:/R1/STREAM.STR, area offset = 200002, lba = 19200002\"\n" \
	"\t\t....\n" \
	"\nRemarks:\n" \
	"\t 1. In order to create bad sector, make sure the disk supports one of the following:\n" \
	"\t\t  - 	SCT long access\n" \
	"\t\t  - 	Write UNC\n" \
	"\t    This information can be given by ident command.\n" \
	"\t 2. Trying to create a bad a sector in a sector that is already bad would make no change\n" \
	"\t 3. The utility doesn't support recovery of a bad sector but only can write zero to the \n" \
	"\t    bad sector location, see scan command.\n" \


#define SCAN_HELP \
	"\nPurpose:\n" \
	"\t  Scan a region for bad sectors and with option to fix the bad sector by writing zero. \n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils scan <region_locator> [-map] [- write-zero]\n" \
	"\nArgument:\n" \
	"\t  <region_locator> - String of the form device_locator:area_type[:path][:offset:{num_sectors|END_AREA}]\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda , /dev/sda1.\n" \
	"\t\t - area_type is one of the possible area types.\n" \
	"\t\t  (See below for detailed description of each area type).\n" \
	"\t\t - path is the full path of the requested directory/file .it must be specified if and only if the area type is PATH.\n" \
	"\t\t - offset and {num_sectors|END_AREA} specify a restricted range within the area. If not specified, the entire area is considered.\n" \
	"\t\t  (See below for address remarks).\n" \
	"\nOptions:\n" \
	"\t  -map -        In case the area locator is PART, display the mapping of each bad sector that was found \n" \
	"\t                to its specific area locator. For other areas it make no different.\n" \
	"\t                For more bad sectors add - max option.\n" \
	"\t  -write-zero - Fix every bad sector that was found, by writing 0 to its lba.\n" \
	"\nOutput:\n" \
	"\tFor every bad sector founded, the following message shall be issued:\n" \
	"\t\"Bad sector was found: area = <area_type>, area offset = <offset>, lba = <lba>\"\n\n" \
	"\tFor every bad sector founded and was fixed the following message shall be issued:\n" \
	"\t\"Bad Sector was found: area = <area_type>, area offset = <offset>, lba = <lba>. address was set with zero.\"\n\n" \
	"\tIf there is lack of some low level support, scan is perform with regular read. In this case we can only give approximation \n" \
	"\tfor the bad sector location (region_locator start address <= bad sector address <= approximation address).\n" \
	"\tThe following message shall be issued:\n" \
	"\t\"Read operation failed, assuming there is bad sector near (<=): area = <area_type>, area offset = <offset>, lba = <lba>.\"\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils scan /dev/sda1:PART -map\n" \
	"\tScans the entire partition for bad sectors and map each bad sector to its area:\n" \
	"\t\t\"Bad sector was found: area = BOOT, area offset = 0, lba = 63\"\n" \
	"\t\t\"Bad sector was found: area = DFAT1, area offset = 224, lba = 319\"\n" \
	"\t\t\"Bad sector was found: area = PATH:R13/STREAM.STR, area offset = 1850, lba = 155181\"\n" \
	"\t\t\"Bad sector was found: area = unknown, area offset = 0, lba = 181790\"\n" \
	"\t\t....\n\n" \
	"\t>> xtvfs_utils scan /dev/sda1:PATH:STREAM.STR -write-zero\n" \
	"\tScans the file and write zero to each bad sector that is found:\n" \
	"\t\t\"Bad Sector was found: area = PATH:STREAM.STR, area offset = 1850, lba = 155181. address was set with zero.\"\n" \


#define XTVFSLS_HELP \
	"\nPurpose:\n" \
	"\t  Display all files under specific directory in XTVFS partition.\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils xtvfsls [-r] <path_locator>\n" \
	"\nArgument:\n" \
	"\t- r: perform the command recursively on sub-directory.\n" \
	"\t- <path_locator> - String of the form device_locator:PATH:path\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t\t - PATH is the relevant area type that needed here.\n" \
	"\t\t - path is the full path of the requested directory/file (in our case its only directory) \n" \
	"\nOutput:\n" \
	"\tFor every file in the directory, the following message shall be issued:\n" \
	"\t\"{DIR|FILE}  <file_name>   size(in bytes): <file_size>\"\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils  xtvfsls /dev/sda1:PATH:/R1\n" \
	"\tListed all files under R1 directory:\n" \
	"\t\t\"FILE: STREAM.STR  size(in bytes): 3276158\"\n" \
	"\t\t\"FILE: DATA        size(in bytes): 32768\"\n" \
	"\t\t\"DIR:  R2          size(in bytes): 0\"\n" \

#define MAPLBA_HELP \
	"\nPurpose:\n" \
	"\t  For a given LBA, find the specific area its mapped to in XTVFS partition. \n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils maplba <lba> <device_locator>\n" \
	"\nArgument:\n" \
	"\t- <lba> - The absolute address on the disk to be mapped .\n" \
	"\t- <device_locator> - String that identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t                     In this command device_locator can be only XTVFS partition.\n" \
	"\nOutput:\n" \
	"\tDisplay the lba mapping:\n" \
	"\t\"LBA <lba> is mapped to: area = <area_type>, area offset = <offset>\"\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils  maplba 63 /dev/sda1\n" \
	"\tFind the map of address 63 on the disk in XTVFS partition (/dev/sda1):\n" \
	"\t\t\"LBA 63 is mapped to: area = BOOT, area offset = 0\"\n" \
	"\t>> xtvfs_utils  maplba 0 /dev/sda1\n" \
	"\tFind the map of address 0 on the disk in XTVFS partition (/dev/sda1).\n" \
	"\tAddress 0 is not in XTVFS partition (the partition starts at address 63)\n" \
	"\tso the map result will be unknown: \n" \
	"\t\t\"LBA 63 is mapped to: area = unknown, area offset = 0\"\n" \

#define MAPREGION_HELP \
	"\nPurpose:\n" \
	"\t  For a given region in XTVFS partition, find the specific LBAs it's mapped to in.\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils mapregion <region_locator>\n" \
	"\nArgument:\n" \
	"\t  <region_locator> - String of the form device_locator:area_type[:path][:offset:{num_sectors|END_AREA}]\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda , /dev/sda1.\n" \
	"\t\t - area_type is one of the possible area types.\n" \
	"\t\t  (See below for detailed description of each area type).\n" \
	"\t\t - path is the full path of the requested directory/file .it must be specified if and only if the area type is PATH.\n" \
	"\t\t - offset and {num_sectors|END_AREA} specify a restricted range within the area. If not specified, the entire area is considered.\n" \
	"\t\t  (See below for address remarks).\n" \
	"\nOutput:\n" \
	"\tFor every contiguous chunk in the region, the following message shall be issued:\n" \
	"\t\"Map region: area = <area_type>, area offset = <offset>, lba = <lba>, count = <count>\"\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils mapregion /dev/sda1:VFAT1\n" \
	"\tMap first copy of the FAT (for stream) to its LBAs:\n" \
	"\t\t\"Map region: area = VFAT1, area offset = 0, lba = 152700, count = 1632\"\n" \
	"\t>> xtvfs_utils mapregion /dev/sda1:PATH:STREAM.STR:0:12032\n" \
	"\tMap first 12032 sectors of STREAM.STR file to its LBAs:\n" \
	"\t\t\"Map region: area = PATH:STREAM.STR, area offset = 0, lba = 1550848, count = 6016\"\n" \
	"\t\t\"Map region: area = PATH:STREAM.STR, area offset = 6016, lba = 1574912, count = 6016\"\n" \

#define WIPE_HELP \
	"\nPurpose:\n" \
	"\t  Wipe the requested region by writing zeros. \n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils wipe <region_locator>\n" \
	"\nArgument:\n" \
	"\t  <region_locator> - String of the form device_locator:area_type[:path][:offset:{num_sectors|END_AREA}]\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda , /dev/sda1.\n" \
	"\t\t - area_type is one of the possible area types.\n" \
	"\t\t  (See below for detailed description of each area type).\n" \
	"\t\t - path is the full path of the requested directory/file .it must be specified if and only if the area type is PATH.\n" \
	"\t\t - offset and {num_sectors|END_AREA} specify a restricted range within the area. If not specified, the entire area is considered.\n" \
	"\t\t  (See below for address remarks).\n" \
	"\nOutput:\n" \
	"\tFor every contiguous chunk that was wiped, the following message shall be issued:\n" \
	"\t\"Wipe area = <area_type>, area offset = <offset>, lba = <lba>, count = <count>\"\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils wipe /dev/sda:DEV:0:1\n" \
	"\tWipe the boot sector (the MBR) of the device:\n" \
	"\t\t\"Wipe area = DEV, area offset = 0, lba = 0, count = 1\"\n" \
	"\t>> xtvfs_utils wipe /dev/sda1:PATH:STREAM.STR :6012:10\n" \
	"\tWipe 10 sectors in the file which are not contiguous on the disk:\n" \
	"\t\t\"Wipe area = PATH:STREAM.STR, area offset = 6012, lba = 155101, count = 4\"\n" \
	"\t\t\"Wipe area = PATH:STREAM.STR, area offset = 6016, lba = 188801, count = 6\"\n" \

#define SPINDOWN_HELP \
	"\nPurpose:\n" \
	"\t   Change disk power state. It can be one of the followed: on, off, idle, standby or sleep.\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils spindown <on|off|idle|standby|sleep> <device_locator>\n" \
	"\nArgument:\n" \
	"\t- <device_locator> - String that identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t 					In this command device_locator can be only a whole physical device (not a partition).\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils spindown off /dev/sda\n" \
	"\tChange disk power state to off.\n" \

#define FREESPACE_HELP \
	"\nPurpose:\n" \
	"\t  Display XTVFS partition free space (gives indication for disk fragmentation).\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils freespace <device_locator>\n" \
	"\nArgument:\n" \
	"\t- <device_locator> - String that identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t                     In this command device_locator can be only XTVFS partition.\n" \
	"\nOutput:\n" \
	"\tDisplay linked free space of DATA and STREAM partitions.\n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils freespace /dev/sda1\n" \
	"\tSome of the output:\n" \
	"\t\t\"Num Clusters        =  192971\"\n" \
	"\t\t\"Known Free Clusters =  179455\"\n" \
	"\t\t\"Start      Length\"\n" \
	"\t\t\"106  :      896\"\n" \
	"\t\t\"1238 :       4\"\n" \
	"\t\t\"1243 :       1\"\n" \

#define COPY_HELP \
	"\nPurpose:\n" \
	"\t  Copy a single file or contents of directory from XTVFS partition into another partition and vice versa.\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils copy  [-r] <direction> <source> <target>\n" \
	"\nArgument:\n" \
	"\t  <direction> - 0 - XTVFS to XTVFS\n" \
	"\t                1 - XTVFS to other.\n" \
	"\t                2 - other to XTVFS.\n" \
	"\t  <source> / <target> - for XTVFS file use <path_locator>, for other use <native_path>. \n" \
	"\t- <path_locator> - String of the form device_locator:PATH:path\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t\t - PATH is the relevant area type that needed here.\n" \
	"\t\t - path is the full path of the requested directory/file (in our case its only file) \n" \
	"\t- <native_path> - full path of a file e.g /mnt/nfs/STREAM.STR\n" \
	"\t - r is an option to be used to copy directory contents recursivly "\
	"\nExamples:\n" \
	"\t>> xtvfs_utils copy 1 /dev/sda1:PATH:S7/STREAM.STR /mnt/nfs/STR_CP.STR\n" \
	"\tCopy S7/STREAM.STR from XTVFS partition to /mnt/nfs/STR_CP.STR\n" \
	"\t>> xtvfs_utils copy 2 /mnt/nfs/STREAM.STR /dev/sda1:PATH:S7/STREAM.STR \n" \
	"\tCopy /mnt/nfs/STREAM.STR to XTVFS partition in S7/STREAM.STR.\n" \
	"\t>> xtvfs_utils copy -r 1 /dev/sda1:PATH:S7/ /mnt/nfs/\n" \
	"\tCopy contents of S7 from XTVFS partition to /mnt/nfs/\n" \
	"\t>> xtvfs_utils copy -r 2 /mnt/nfs/ /dev/sda1:PATH:S7/\n" \
	"\tCopy /mnt/nfs/to XTVFS partition in S7/\n" \
	"\tIf any directory already exists it will not be overwritten and copy will be stopped there\n" \
	"\tIf STREAM.STR already exists it will overwrite it.\n" \


/* general help */ 

#define AREA_TYPES_HELP \
	"\nxtvfs_utils defines the following area types:\n" \
	"\tDEV - An entire device\n" \
	"\tPART - An entire partition\n" \
	"\tBOOT - FAT 32 boot sector\n" \
	"\tFSINFO - FAT32 FSInfo sector\n" \
	"\tADS1 - Additional Data Sector\n" \
	"\tADS2 - Additional Data Sector backup\n" \
	"\tDFAT1 - first copy of the FAT for data\n" \
	"\tDFAT2 - second copy of the FAT for data\n" \
	"\tVFAT1 - first copy of the FAT for stream\n" \
	"\tVFAT2 - second copy of the FAT for stream\n" \
	"\tRDIR1 - root directory\n" \
	"\tRDIR2 - root directory copy (backup)\n" \
	"\tRDCS1 - root directory copy backup start cluster\n" \
	"\tRDCS2 - root directory copy backup start cluster (backup)\n" \
	"\tPATH	- path within XTVFS partition\n"\
	"  DEV area type is related to any physical device ( e.g /dev/sda) and can be set with device_locator of this kind only (and not a partiton).\n" \
	"  All other area types are related to an XTVFS partition ( e.g /dev/sda1 , /dev/sda3) and can be set with device_locator of this kind only.\n" \

#define ADDRESS_HELP \
	"\nAddress remark:\n" \
	"\t1.  LBA is the absolute address of a sector (512 bytes) on the disk.\n" \
	"\t2.  Area offset is the relative address of a sector within the area.\n" \
	"\t3.  In stream file the offset is according to the FAT chain and not the EXTENT.\n" \

#define MAKEDIR_HELP \
	"\nPurpose:\n" \
	"\t  Creates new directory on XTVFS or other FS (one level below existing folder)\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils makedir <path_locator>\n" \
	"\nArgument:\n" \
	"\t- <path_locator> - String of the form device_locator:PATH:path\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t\t - PATH is the relevant area type that needed here.\n" \
	"\t\t - path is the full path of the requested directory/file (in our case its only directory) \n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils  makedir /dev/sda1:PATH:/R1\n" \
	"\tCreates R1 directory\n" \


#define REMOVEDIR_HELP \
	"\nPurpose:\n" \
	"\t  Removes a directory on XTVFS\n" \
	"\nSynopsis:\n" \
	"\t  xtvfs_utils removedir <path_locator>\n" \
	"\nArgument:\n" \
	"\t- <path_locator> - String of the form device_locator:PATH:path\n" \
	"\t\t - device_locator is a string identifying a storage media device e.g /dev/sda, /dev/sda1.\n" \
	"\t\t - PATH is the relevant area type that needed here.\n" \
	"\t\t - path is the full path of the requested directory/file (in our case its only directory) \n" \
	"\nExamples:\n" \
	"\t>> xtvfs_utils  removedir /dev/sda1:PATH:/R1\n" \
	"\tRemoves R1 directory \n" \


/* not supported yet */


#define LSFILES_HELP \
"Purpose: Analyze all files under specific directory. \n" \
"\t  For each file: \n" \
"\t  1. Display file details (name, size, FAT chain size) \n" \
"\t  2. Check that: \n" \
"\t\t  a. file size in clusters and file size from the FAT are equal.\n" \
"\t\t  b. the last entry in the chain is terminated.\n" \
"\t\t  c. for stream file - EXTENT file and file chain in the FAT are the same.\n" \
"Synopsis: xtvfs_utils  lsfiles directory_path_locator [-r] [-verbose] \n" \
"\t- path_locator: represents a directory/file in a XTVFS partition.\n" \
"\t\tThe path locator string consists of a device locator (e.g /dev/hda) followed by a colon and the string 'PATH',\n" \
"\t\tfollowed by yet another colon followed by the full path.\n" \
"\t- r: perform the command recursively on sub-directory.\n" \
"\t- verbose: display more details about the chunks in the FAT (contiguous clusters) and the EXTENT file.\n" \
"\t\tExample:\n" \
"\t\t/dev/hda:PATH:/R1\n" \
"\nOutput:\n" \
"In case of success, the output for this call will be list of the files, their details and errors.\n\n" \




/*** end commands help string ***/

/* 
	check and raise error.
	parameters:
	in: Cond   - the condition to be checked ( like argc >= 1).
	in: Status - instance of XTVFS_UTL_STAT.
	in: Value   - the values to be set in parameter Status in case condition is false.
	in: str1, str2   - In case condition is false , copy str1 and str2 to global variables 
	                      and use them when printing the error string message of XTVFS_UTL_STAT 
	                      (see s_xtvfsutl_error_strings array and xtvfsutl_print_error_message function). 
	                      if there is no need in str1, str2 - they should be set with empty string ("").
	REMARK:  
      str1 and str2 must point to a static location and not change after being set once!
*/
#define CHECK_AND_SET_STR(cond, status, value, str1, str2) \
if(!(cond)) { \
		s_err_str1 = str1; \
		s_err_str2 = str2; \
	 	XERR_CHECK_RAISE(cond, status, value);  \
}

/* 
  use in the error string format - 
        EMPTY_1 in case one of str1/str2 is not in used (empty) 
		EMPTY_2 in case both  str1 and str2 are not in used (empty)
*/
#define EMPTY_1 "%s"
#define EMPTY_2 "%s%s"


/*** Max defines ***/
#define MAX_OPTION_STRING (20)
#define MAX_NON_OPTION_ARGS (20)
#define MAX_OFFSET_LENGTH (25) /* maximum length of the "offset:size" of a range
								 string. Based on twice maximum 32 bits in decimal 
								 representation + the ":" + some extra. */
#define MAX_AREA_LOCATOR_SIZE (300) /* 200 for path and the 100 is more than enough 
								    for the rest */

/*** Enum of xtvfs utils error status ***/
typedef enum _XTVFS_UTL_STAT
{
	XTVFS_UTL_STAT_OK = 0,
	XTVFS_UTL_STAT_ERROR,
	XTVFS_UTL_STAT_USAGE,
	XTVFS_UTL_STAT_UNKOWN_COMMAND,
	XTVFS_UTL_STAT_UNSUPPORTED_COMMAND,
	XTVFS_UTL_STAT_UNKOWN_OPTION,
	XTVFS_UTL_STAT_INVALID_OPTION, /* option exists for xtvfs utils in general but 
								      not for a specific command */
	XTVFS_UTL_STAT_INVALID_OPTION_FOR_AREA, /* e.g. map option for device area (scan operation) */
	XTVFS_UTL_STAT_INVALID_OPTION_COMBINATION,
	XTVFS_UTL_STAT_MISSING_ARGUMENT_FOR_OPTION, /* can only be discovered if option is 
												   last argument in command line. */
	XTVFS_UTL_STAT_INVALID_ARGUMENT_FOR_OPTION, /* e.g. an option expects an integer and 
												  gets some non-digit string */
	XTVFS_UTL_STAT_MISSING_ARGUMENT,
	XTVFS_UTL_STAT_WRONG_REGION_OFFSET_FORMAT,
	XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE,
	XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FORMAT,
	XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS,
	XTVFS_UTL_STAT_RANGE_OUT_OF_AREA,
	XTVFS_UTL_STAT_MISSIMG_OPTION,
	XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FOR_COMMAND,
	XTVFS_UTL_STAT_WRONG_DEVICE_LOCATOR,
	XTVFS_UTL_STAT_WRONG_LBA_TO_MAP,
	XTVFS_UTL_STAT_WRONG_POWER_STATE
} XTVFS_UTL_STAT;


/*** Enum of all commands ***/
typedef enum _COMMAND_ID
{
	E_COMMAND_ID_NONE = 0,
	E_COMMAND_ID_VERSION,
	E_COMMAND_ID_LSCOMMANDS,
	E_COMMAND_ID_IDENT,
	E_COMMAND_ID_MKBADSECTOR,
	E_COMMAND_ID_SCAN,
	E_COMMAND_ID_XTVFSLS,
	E_COMMAND_ID_MAPLBA,
	E_COMMAND_ID_WIPE,
	E_COMMAND_ID_SPINDOWN,
	E_COMMAND_ID_FREESPACE,
	E_COMMAND_ID_MAPREGION,
	E_COMMAND_ID_MAKEDIR,
	E_COMMAND_ID_REMOVEDIR,
	/* not supported yet */
	E_COMMAND_ID_DEVCHECK,
	E_COMMAND_ID_LSFILES,
	E_COMMAND_ID_PRINTSECTORS,
	E_COMMAND_ID_COPY,
	E_COMMAND_ID_CLONE,
	E_COMMAND_ID_FORMAT,
	E_COMMAND_ID_DELETE,
} COMMAND_ID;

/*** Enum of all commands options (bitmap) ***/
typedef enum _OPT_ID
{
	F_OPT_ID_NONE = 0,
	F_OPT_ID_HELP = 0x01,
	F_OPT_ID_VERBOSE = 0x02,
	F_OPT_ID_ALL = 0x04,
	F_OPT_ID_INTERVAL = 0x08,
	F_OPT_ID_PERCENT = 0x10,
	F_OPT_ID_MAX_BAD_SECTORS = 0x20,
	F_OPT_ID_ECHO_ONLY  = 0x40,
	F_OPT_ID_MAPLBA = 0x80,
	F_OPT_ID_WRITE_ZERO = 0x100,
	F_OPT_ID_PARTITION = 0x200,
	F_OPT_ID_CLEAR = 0x400,
	F_OPT_ID_DISK = 0x800,
	F_OPT_ID_FAST = 0x1000,
	F_OPT_ID_PRINT_COMMAND = 0x2000,
	F_OPT_ID_ON_BAD_SECTOR = 0x4000,
	F_OPT_ID_RECURSIVE = 0x8000,
	F_OPT_ID_NO_CACHE = 0x10000
} OPT_ID;
/*** Define the options of a specific command (bitmap)  ***/
#define GENERAL_OPTIONS (F_OPT_ID_HELP | F_OPT_ID_VERBOSE) /* for all commands */
#define MKBADSECTORS_OPTIONS (F_OPT_ID_ALL | F_OPT_ID_INTERVAL | \
	                      F_OPT_ID_PERCENT | F_OPT_ID_MAX_BAD_SECTORS | \
						  F_OPT_ID_ECHO_ONLY)
#define SCAN_OPTIONS (F_OPT_ID_MAPLBA | F_OPT_ID_WRITE_ZERO)
#define XTVFSLS_OPTIONS (F_OPT_ID_RECURSIVE)
#define LSFILES_OPTIONS (F_OPT_ID_RECURSIVE)
#define COPY_OPTIONS (F_OPT_ID_RECURSIVE)

typedef unsigned long OPT_ID_BITMAP;

/*** Enum of report file (bitmap) ***/
typedef enum _RPT_FLAGS
{
	F_RPT_NONE = 0,
	F_RPT_FAT_EXT = 0x01
} RPT_FLAGS;

/*** holds information related to a specific option ***/
typedef struct _OPTION 
{
	OPT_ID	id;								/* identifier of this option - 
											   for the code use */
	char	opt_string[MAX_OPTION_STRING];	/* string in the command line, not 
											   including preceding hyphen (-) - 
											   for input check */
	int		arg_required;					/* 1 if this option requires argument - 
											   for input check */
	char	* value;						/* pointer to the string holding the 
											  argument - for saving input param */
} XTVFSUTL_OPTION;

/*** holds information related to a specific command ***/
typedef struct _COMMAND_INFO
{
	COMMAND_ID		cmd_id;				/* identifier of the command - 
										   for the code use */
	char			*command_name;		/* string in the command line - 
										   for input check */
	int				is_supported;		/* 1 if command supported - 
										   for input check */
	OPT_ID_BITMAP	relevant_options;	/* for input check */
	OPT_ID_BITMAP	chosen_options;		/* for saving input options */
	char			*help_string;		/* for help option */
} XTVFSUTL_COMMAND;

/* used for maping area type string name to its id */
typedef struct _AREA_TYPE_DESCRIPTION
{
	XTVFS_DISK_REGION_TYPE	area_type_id;
	char		*type_name;
} AREA_TYPE_DESCRIPTION;

/* for spindown command - used for maping power state string name to its id */
typedef struct _POWER_STATE_DESCRIPTION
{
	XTV_POWER_STATE	power_state_id;
	char		*state_name;
} POWER_STATE_DESCRIPTION;


/*** Structures which hold parameters related to a specific command ***/

typedef struct _MKBADSECTORS_PARAMS
{
	char			device_name[MAX_DEVICE_NAME_BUFFER];
	DATS_REGION  	*p_region;
	OPT_ID_BITMAP	chosen_options;
	int				interval;
	int				percentage;
	unsigned long	how_many;
	int				echo_only;
} MKBADSECTORS_PARAMS;

typedef struct _SCAN_PARAMS {
	DATS_REGION		*p_region ; 
	int				should_map_part ; 	
	int				should_fix ;
	char			device_name[MAX_DEVICE_NAME_BUFFER]; 
} SCAN_PARAMS;
 
/* used for wipe /  map region  */
typedef struct _GENERAL_PARAMS {
	DATS_REGION		*p_region; 
	char			device_name[MAX_DEVICE_NAME_BUFFER];
}GENERAL_PARAMS;

/* used for lsfiles / xtvfsls */
typedef struct _LSFILES_PARAMS {
	DATS_REGION		*p_region; 
	int				isRecursive; 
	char			device_name[MAX_DEVICE_NAME_BUFFER];
	int				isVerbose;
}LSFILES_PARAMS;

typedef struct _COPY_PARAMS {
	DATS_REGION		*p_region_source ; 
	DATS_REGION		*p_region_target; 
	int				isRecursive;
	char			device_name[MAX_DEVICE_NAME_BUFFER];
}COPY_PARAMS;

typedef struct _DIR_PARAMS {
	DATS_REGION		*p_region_source ; 
	char			device_name[MAX_DEVICE_NAME_BUFFER];
}DIR_PARAMS;

/*** holds the error string of each XTVFS_UTL_STAT ***/
typedef struct _XTVFSUTL_ERROR_STRINGS
{
	XTVFS_UTL_STAT	status;
	char			*formatted_string;
} XTVFSUTL_ERROR_STRINGS;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* 
	the following array is used both as a definition of all options for parse time 
	and as a storage for options read from the command line.
	All fields except the "value" field are initialized statically.
	The "value" field is initialized by the function xtvfsutl_read_strip_options 
	for options that have been correctly set. 
*/
static XTVFSUTL_OPTION s_xtvfsutl_options[] = {	
/*	id							string				arg_required	value */
	{F_OPT_ID_VERBOSE,			"verbose",			0,				0},
	{F_OPT_ID_INTERVAL,			"interval",			1,				0},
	{F_OPT_ID_PERCENT,			"percentage",		1,				0},
	{F_OPT_ID_ALL,				"all",				0,				0},
	{F_OPT_ID_MAX_BAD_SECTORS,	"max",				1,				0},
	{F_OPT_ID_ECHO_ONLY,		"echo-only",		0,				0},
	{F_OPT_ID_HELP,				"help",				0,				0},
	{F_OPT_ID_WRITE_ZERO,		"write-zero",		0,				0},
	{F_OPT_ID_MAPLBA,			"map",				0,				0},
	{F_OPT_ID_RECURSIVE,		"r",		0,				0},
	{F_OPT_ID_NO_CACHE,			"no-cache",			0,				0} 
};

/* 
	the following array is used both as a definition of all commands for parse time 
	and as a storage for options read from the command line.
	All fields except the "chosen_options" field are initialized statically.
	The "chosen_options" field is initialized by the function xtvfsutl_read_strip_options 
	for options that have been correctly set. 
*/
static XTVFSUTL_COMMAND s_xtvfsutl_commands[] = {	
/*	ID							Name			Supported	relevant				chosen options		HELP string*/
	{E_COMMAND_ID_VERSION,		"version",		1,			F_OPT_ID_NONE,				0,				VERSION_HELP},
	{E_COMMAND_ID_LSCOMMANDS,	"lscommands",	1,			F_OPT_ID_NONE,				0,				LSCOMMANDS_HELP},
	{E_COMMAND_ID_IDENT,		"ident",		1,			F_OPT_ID_NONE,				0,				IDENT_HELP},
	{E_COMMAND_ID_MKBADSECTOR,	"mkbadsector",	1,			MKBADSECTORS_OPTIONS,		0,				MKBADSEC_HELP AREA_TYPES_HELP  ADDRESS_HELP},
	{E_COMMAND_ID_SCAN,			"scan",			1,			SCAN_OPTIONS,				0,				SCAN_HELP AREA_TYPES_HELP ADDRESS_HELP},
	{E_COMMAND_ID_XTVFSLS,		"xtvfsls",		1,			XTVFSLS_OPTIONS,				0,			XTVFSLS_HELP},
	{E_COMMAND_ID_MAPLBA,		"maplba",		1,			F_OPT_ID_NONE,				0,				MAPLBA_HELP},
	{E_COMMAND_ID_MAPREGION,	"mapregion",	1,			F_OPT_ID_NONE,				0,				MAPREGION_HELP AREA_TYPES_HELP ADDRESS_HELP},
	{E_COMMAND_ID_WIPE,			"wipe",			1,			F_OPT_ID_NONE,				0,				WIPE_HELP ADDRESS_HELP},
	{E_COMMAND_ID_SPINDOWN,		"spindown",		1,			F_OPT_ID_NONE,				0,				SPINDOWN_HELP},
	{E_COMMAND_ID_FREESPACE,	"freespace",	1,			F_OPT_ID_NONE,				0,				FREESPACE_HELP},
	{E_COMMAND_ID_COPY,			"copy",			1,			COPY_OPTIONS,				0,				COPY_HELP},
	{E_COMMAND_ID_MAKEDIR,	"makedir",	1,			F_OPT_ID_NONE,				0,				MAKEDIR_HELP},
	{E_COMMAND_ID_LSFILES,		"lsfiles",		0,			LSFILES_OPTIONS,			0,				LSFILES_HELP},
	{E_COMMAND_ID_DEVCHECK,		"devcheck",		0,			F_OPT_ID_NONE,				0,				NO_HELP},
	{E_COMMAND_ID_PRINTSECTORS,	"printsectors",	0,			F_OPT_ID_NONE,				0,				NO_HELP},
	{E_COMMAND_ID_CLONE,		"clone",		0,			F_OPT_ID_NONE,				0,				NO_HELP},
	{E_COMMAND_ID_FORMAT,		"format",		0,			F_OPT_ID_NONE,				0,				NO_HELP},
	{E_COMMAND_ID_DELETE,		"delete",		0,			F_OPT_ID_NONE,				0,				NO_HELP},
	{E_COMMAND_ID_REMOVEDIR,	"removedir",	1,			F_OPT_ID_NONE,				0,				REMOVEDIR_HELP},
};



static XTVFSUTL_COMMAND *s_cmd_info = 0;

/* currently there is only a need for a single region locator. Here it is. */
static DATS_REGION s_region;

static DATS_REGION s_region_copy[2]; /* FOR COPY COMMAND */

/* holds the name string of all region type - It's used for parsing */
static AREA_TYPE_DESCRIPTION s_area_types[] = {
	{XTVFS_DISK_REGION_DEVICE, "DEV"},
	{XTVFS_DISK_REGION_PARTITION, "PART"},
	{XTVFS_DISK_REGION_BOOT_SECTOR,"BOOT"},	
	{XTVFS_DISK_REGION_FSINFO,"FSINFO"},
	{XTVFS_DISK_REGION_FSINFO_BACKUP,"FSINFO_BACKUP"}, 
	{XTVFS_DISK_REGION_ADDITIONAL,"ADS1"},
	{XTVFS_DISK_REGION_ADDITIONAL_BACKUP,"ADS2"},
	{XTVFS_DISK_REGION_DFAT_ONE,"DFAT1"},
	{XTVFS_DISK_REGION_DFAT_TWO,"DFAT2"},
	{XTVFS_DISK_REGION_VFAT_ONE,"VFAT1"},
	{XTVFS_DISK_REGION_VFAT_TWO,"VFAT2"},
	{XTVFS_DISK_REGION_ROOTDIR,"RDIR1"},
	{XTVFS_DISK_REGION_ROOTDIR_CPY,"RDIR2"},
	{XTVFS_DISK_REGION_ROOTDIR_CPY_START,"RDCS1"},
	{XTVFS_DISK_REGION_ROOTDIR_CPY_START_BACKUP,"RDCS2"}, 
	{XTVFS_DISK_REGION_PATH,"PATH"}
};

/* holds the name string of all power states - It's used for parsing */
static POWER_STATE_DESCRIPTION s_power_state_types[] = {
	{E_XTV_POWER_STATE_ON, "on"},
	{E_XTV_POWER_STATE_OFF, "off"},
	{E_XTV_POWER_STATE_IDLE,"idle"},	
	{E_XTV_POWER_STATE_STAND_BY,"standby"},
	{E_XTV_POWER_STATE_SLEEP,"sleep"},
};

/* holds the error string massage of all xtvfs utils statuses. */
static XTVFSUTL_ERROR_STRINGS s_xtvfsutl_error_strings[] = {
	{XTVFS_UTL_STAT_ERROR, "general error.\n" EMPTY_2}, /* both strings empty. */
	{XTVFS_UTL_STAT_USAGE, "usage: %s [command] [locator argument] [options]\nFor the list of commands run %s lscommands\n"}, /*both arguments should contain argv[0] (program name) */
	{XTVFS_UTL_STAT_UNKOWN_COMMAND, "unknown command %s\nFor list of command arguments run %s lscommands.\n"}, /* first argument should contain command name. Second argument should be empty.*/
	{XTVFS_UTL_STAT_UNSUPPORTED_COMMAND, "unsupported command %s\n" EMPTY_1}, /* first argument should contain command name. Second argument should be empty.*/
	{XTVFS_UTL_STAT_UNKOWN_OPTION, "unknown option %s\n" EMPTY_1}, /* first argument should contain option name. Second argument should be empty.*/
	{XTVFS_UTL_STAT_INVALID_OPTION,  "invalid option %s for command %s\n"}, /* first argument should contain option name. Second argument should contain command name. */
	{XTVFS_UTL_STAT_INVALID_OPTION_FOR_AREA,  "invalid option %s for area %s\n"}, /* first argument should contain option name. Second argument should contain area type name. */
	{XTVFS_UTL_STAT_INVALID_OPTION_COMBINATION, "options %s and %s are mutualy exclusive\n"}, /* first and second arguments should contain option names. */
	{XTVFS_UTL_STAT_MISSING_ARGUMENT_FOR_OPTION,  "missing argument for option %s\n" EMPTY_1}, /* first argument should contain option name. section option should be empty. */
	{XTVFS_UTL_STAT_INVALID_ARGUMENT_FOR_OPTION,  "invalid argument %s for option %s\n"}, /* first argument should be option value. Second argument should be option name. */
	{XTVFS_UTL_STAT_MISSING_ARGUMENT, "missing argument %s for %s\n"}, /* first argument should be missing argument name. Second should be the command name or description. */
	{XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, "missing region locator after device %s\n" EMPTY_1}, /* first argument should be device name. Second should empty. */
	{XTVFS_UTL_STAT_WRONG_REGION_OFFSET_FORMAT, "%s is not valid as offset and number of sectors for a region\n" EMPTY_1}, /* first arguent should be the part right after the area of a region. Second is empty. */
	{XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FORMAT, "%s is not a valid area locator\n" EMPTY_1}, /* first element is the area locator. Second is empty.*/
	{XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "too many arguments\n" EMPTY_2}, /* both empty. */
	{XTVFS_UTL_STAT_RANGE_OUT_OF_AREA, "range specified by offset %s and number sectors %s is out of the range of the area specified\n"}, /* first element offest, second element number of sectors */
	{XTVFS_UTL_STAT_MISSIMG_OPTION, " -%s option is required \n" EMPTY_1}, /* first argument is the requested option. Second empty. */
	{XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FOR_COMMAND, "%s is the only area which is allowed for %s\n"},
	{XTVFS_UTL_STAT_WRONG_LBA_TO_MAP, "invalid lba to map\n" EMPTY_2}, /* both empty. */
	{XTVFS_UTL_STAT_WRONG_DEVICE_LOCATOR, "invalid device locator for command. %s\n" EMPTY_1},/* first argument explain the valid device locator for command. Second empty. */
	{XTVFS_UTL_STAT_WRONG_POWER_STATE, "invalid power state\n" EMPTY_2},/* both empty. */

};


/* 
  hold all arguments that are not options, in the same order they appear in 
  the command line. initialized by the function xtvfsutl_read_strip_options 
*/
static void*	s_non_option_argv[MAX_NON_OPTION_ARGS];
static int		s_non_option_argc = 0;

/* 
  global variables for holding strings that are required 
  for the error string massage. 
*/
static char *s_err_str1 = "";
static char *s_err_str2 = "";
/* copy of the region locator for error printing. is used in xtvfsutl_read_area_locator */
static char s_area_locator_copy[MAX_AREA_LOCATOR_SIZE]; 

/* version string */
extern const char *xtvfs_ver_version_str;
 /* 0.2 add 3 TB support */
char *utils_ver = "UTILS_0.3"; /* 0.3 add copy recursive, add rmdir, mkdir  */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef MOR_TEST
extern	void OSInit(void); 
#endif

/**** Command Handlers ****/

/* list command command */
static void xtvfsutl_handle_lscommands(void);

/* ident command - print device info */
static XTVFS_UTL_STAT xtvfsutl_handle_ident(int argc, void *argv[], XTVFSUTL_COMMAND *command);

/* bad sector command*/
static XTVFS_UTL_STAT xtvfsutl_handle_mkbadsector(int argc, void *argv[], XTVFSUTL_COMMAND *command);
static XTVFS_UTL_STAT xtvfsutl_prepare_mkbadsector_args(int argc, void *argv[], OPT_ID_BITMAP chosen_options, 
														MKBADSECTORS_PARAMS *p_badsectors_params);
static void xtvfsutl_report_bad_sector_create_cb(LBA lba, unsigned long area_offset, 
												          void *private_data);
/* scan command */
static XTVFS_UTL_STAT xtvfsutl_handle_scan(int argc, void *argv[], XTVFSUTL_COMMAND *command); 
static XTVFS_UTL_STAT xtvfsutl_prepare_scan_args(int argc, void *argv[], OPT_ID_BITMAP chosen_options, 
												 SCAN_PARAMS *scan_params);
static void xtvfsutl_report_bad_sector_found_cb(LBA lba, DATS_AREA *p_area, 
												unsigned long area_offset, int is_read_verify, 
												void *private); 
static void xtvfsutl_report_slow_chunk_cb(LBA lba, int chunk_size, void *private); 
static void xtvfsutl_report_progress_cb(LBA lba, int percent_left, void *private); 

/* xtvfsls command*/
static XTVFS_UTL_STAT xtvfsutl_handle_xtvfsls(int argc, void *argv[], XTVFSUTL_COMMAND *command); 
static XTVFS_UTL_STAT xtvfsutl_prepare_xtvfsls_args(int argc, void *argv[], OPT_ID_BITMAP chosen_options, 
													LSFILES_PARAMS *pXtvfsls_params);
static void xtvfsutl_report_file_cb(char *filename, XI64* fsize, int is_dir, void *private); 

/* maplba command */
static XTVFS_UTL_STAT xtvfsutl_handle_maplba(int argc, void *argv[], XTVFSUTL_COMMAND *command); 

/* mapregion command */
static XTVFS_UTL_STAT xtvfsutl_handle_mapregion(int argc, void *argv[], XTVFSUTL_COMMAND *command); 
static XTVFS_UTL_STAT xtvfsutl_prepare_mapregion_args(int argc, void *argv[], 
												 OPT_ID_BITMAP chosen_options, 
												 GENERAL_PARAMS *p_mapregion_params);
static void xtvfsutl_report_chunk_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
										  void *private);

/* wipe command */
static XTVFS_UTL_STAT xtvfsutl_handle_wipe(int argc, void *argv[], XTVFSUTL_COMMAND *command); 
static XTVFS_UTL_STAT xtvfsutl_prepare_wipe_args(int argc, void *argv[], 
												 		OPT_ID_BITMAP chosen_options, 
														 GENERAL_PARAMS *p_wipe_params);
static void xtvfsutl_report_wipe_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
										  void *private);
/* spindown command */
static XTVFS_UTL_STAT xtvfsutl_handle_spindown(int argc, void *argv[], XTVFSUTL_COMMAND *command);

/* freespace command - print free list */
static XTVFS_UTL_STAT xtvfsutl_handle_freespace(int argc, void *argv[], XTVFSUTL_COMMAND *command);


/* lsfiles command - not supported */
static XTVFS_UTL_STAT xtvfsutl_handle_lsfiles(int argc, void *argv[], XTVFSUTL_COMMAND *command); 
static XTVFS_UTL_STAT xtvfsutl_prepare_lsfiles_args(int argc, void *argv[], OPT_ID_BITMAP chosen_options, 
													LSFILES_PARAMS *pLsfiles_params);
/* copy command */
static XTVFS_UTL_STAT xtvfsutl_handle_copy(int argc, void *argv[], XTVFSUTL_COMMAND *command);
static XTVFS_UTL_STAT xtvfsutl_prepare_copy_args(int argc, void *argv[], OPT_ID_BITMAP chosen_options, 
												 COPY_PARAMS *copy_params); 
/* make directory command */
static XTVFS_UTL_STAT xtvfsutl_handle_makedir(int argc, void *argv[], XTVFSUTL_COMMAND *command);
static XTVFS_UTL_STAT xtvfsutl_prepare_makedir_args(int argc, void *argv[],
					OPT_ID_BITMAP chosen_options, DIR_PARAMS *dir_params);
/* remove directory command */
static XTVFS_UTL_STAT xtvfsutl_handle_removedir(int argc, void *argv[], XTVFSUTL_COMMAND *command);
static XTVFS_UTL_STAT xtvfsutl_prepare_removedir_args(int argc, void *argv[],	
					OPT_ID_BITMAP chosen_options, DIR_PARAMS *dir_params);
/* general validity function */
static XTVFS_UTL_STAT xtvfsutl_check_region_validity(DEVICE_HANDLE dev_handle, DATS_REGION *p_region); 

/* Setting the system for Windows */
static void xtvfsutl_prepare_system_to_address_correct_device(char * device_name); 

/**** parsing functions  ****/

/* command parsing */
static XTVFSUTL_COMMAND * xtvfsutl_get_command(char *cmd_name);

/* Option Parsing Functions */
static XTVFS_UTL_STAT xtvfsutl_read_strip_options(int argc, void *argv[], OPT_ID_BITMAP allowed_options, 
												  OPT_ID_BITMAP *p_chosen_options);
static XTVFSUTL_OPTION*	xtvfsutl_find_option_by_name(char *name);
static XTVFSUTL_OPTION*	xtvfsutl_find_option_by_id(OPT_ID id);
static char* xtvfsutl_if_option_get_it(void *arg);

/* Locator Parsing Functions */
static XTVFS_UTL_STAT xtvfsutl_read_region_locator(char *locator_string, DATS_REGION *p_region);
static XTVFS_UTL_STAT xtvfsutl_read_area_locator(char **locator_string, DATS_AREA *p_area);
static void xtvfsutl_read_device_locator(char **locator_string, char *dev_locator);
static XTVFS_DISK_REGION_TYPE xtvfsutl_area_type_str_to_id(char *type_name);
static void xtvfsutl_area_type_id_to_str(DATS_AREA * area ,char *name_result);
static XTV_POWER_STATE xtvfsutl_power_state_str_to_id(char *state_name);


/**** Help and error printing messages ****/

void xtvfsutl_print_error_message(XTVFS_UTL_STAT status, char *str1, char *str2);
void xtvfsutl_print_help_message(XTVFSUTL_COMMAND *p_command_info);
void xtvfsutl_print_dats_error_message(DATS_STATUS dats_status);

/**** Auxiliary Functions ****/

static int xtvfsutl_verify_all_digitis(char *str);
static int xtvfsutl_is_partition(char *device_name);
static char * xtvfsutl_strsep(char **stringp, char delim);
static void xtvfsutl_strreplace(char *p_str, char from, char to);
static char * xtvfsutl_itoa_dec (unsigned long value, char *str);
static void xtvfsutl_dir_name_extractor(char *str, char * tmp);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*
	the main:
		1. Parses and validates the command name and its options.
		2. call the command handle.
	REMARK: 
	when calling xtvfsutl_handle_<command_name> function,  the argv parameter doesn't include the 
	first (process name) and second (command name) arguments.  It also doesn't include all option 
	arguments (arguments starting with '-') and arguments that hold the information for the options. 
	(All of them were checked in the main function).
	
*/
int main(int argc, char *argv[])
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR;
	int cmd_argc;
	void **cmd_argv;
    XDEBUG_DEFINE_FUNC(main);
#ifdef MOR_TEST
	OSInit(); 
#endif	

	/* must have at list 2 args - the xtvfs_utils.exe and command name */
	CHECK_AND_SET_STR(argc >= 2, status, XTVFS_UTL_STAT_USAGE, argv[0], argv[0]);

	/* argv[1] must contain a valid command */
	s_cmd_info = xtvfsutl_get_command(argv[1]);
	CHECK_AND_SET_STR(s_cmd_info != 0, status, XTVFS_UTL_STAT_UNKOWN_COMMAND, 
					  argv[1], argv[0]);
	CHECK_AND_SET_STR(s_cmd_info->is_supported != 0, status, XTVFS_UTL_STAT_UNSUPPORTED_COMMAND, 
		              argv[1], "");

	/* get command options */
	status = xtvfsutl_read_strip_options(argc, (void **)argv, s_cmd_info->relevant_options | GENERAL_OPTIONS, 
										&s_cmd_info->chosen_options);
	XERR_GO(status == XTVFS_UTL_STAT_OK);
	
	/*
	  now s_non_option_argv and s_non_option_argc should be 
	  updated and include only non-option arguments 
	*/
	cmd_argc = s_non_option_argc-2;
	cmd_argv = &s_non_option_argv[2];

	if(s_cmd_info->chosen_options & F_OPT_ID_HELP)
	{
		xtvfsutl_print_help_message(s_cmd_info);
	}
	else { /* call command handle */
		switch(s_cmd_info->cmd_id)
		{
			case E_COMMAND_ID_VERSION:
				printf("version: %s %s\n", utils_ver, xtvfs_ver_version_str);
				break;	
			case E_COMMAND_ID_LSCOMMANDS:
				xtvfsutl_handle_lscommands();
				break;
			case E_COMMAND_ID_IDENT:
				status = xtvfsutl_handle_ident(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_MKBADSECTOR:
				status = xtvfsutl_handle_mkbadsector(cmd_argc, cmd_argv, s_cmd_info);
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_SCAN:
				status = xtvfsutl_handle_scan(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break ;
			case E_COMMAND_ID_XTVFSLS:
				status = xtvfsutl_handle_xtvfsls(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_MAPLBA:
				status = xtvfsutl_handle_maplba(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_MAPREGION:
				status = xtvfsutl_handle_mapregion(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_WIPE:
				status = xtvfsutl_handle_wipe(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_SPINDOWN:
				status = xtvfsutl_handle_spindown(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_FREESPACE:
				status = xtvfsutl_handle_freespace(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_MAKEDIR:
				status = xtvfsutl_handle_makedir(cmd_argc, cmd_argv, s_cmd_info);
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			case E_COMMAND_ID_REMOVEDIR:
				status = xtvfsutl_handle_removedir(cmd_argc,cmd_argv,s_cmd_info);
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break; 
			case E_COMMAND_ID_COPY:
				status = xtvfsutl_handle_copy(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
				/* not supported commands */
			case E_COMMAND_ID_LSFILES:
				status = xtvfsutl_handle_lsfiles(cmd_argc, cmd_argv, s_cmd_info); 
				XERR_GO(status == XTVFS_UTL_STAT_OK);
				break;
			default:
				XDEBUG_ASSERT_ZERO("unexpected command id");
		}
	}
	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT

	if (status != XTVFS_UTL_STAT_OK)
	{
		xtvfsutl_print_error_message(status, s_err_str1, s_err_str2);
	}

	return status;
}

/*****************************************************************************\
  Command Handlers
\*****************************************************************************/


/*^^^^^^^^^^^^^^^^^^^^*\
  lscommands  Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/*
	 Perform lscommands command -  List XTVFSUTL available commands
*/
static void xtvfsutl_handle_lscommands(void)
{
	int i = 0;
	int num_commands = sizeof(s_xtvfsutl_commands) / sizeof(XTVFSUTL_COMMAND);

	printf("List of commands:\n");
	for(i=0;i<num_commands; i++)
	{
		if (s_xtvfsutl_commands[i].is_supported) {
			printf("\t%s\n", s_xtvfsutl_commands[i].command_name);
		}
	}
	printf("for more information run xtvfs_utils <command_name> -help \n");
	return;
}


/*^^^^^^^^^^^^^^^^^^^^*\
  ident  Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform ident command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments and also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the fit error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_ident(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	DATS_STATUS 		dats_status = DATS_STATUS_OK; 
	XTVFS_UTL_STAT 		status = XTVFS_UTL_STAT_ERROR; 
	char 				*device_string;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_ident); 

	/*** step 1: parse the arguments ***/

	/* expecting exactly one argument - the device locator	*/
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "device locator", "ident command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	device_string = (char*)argv[0];

	CHECK_AND_SET_STR(!xtvfsutl_is_partition(device_string), status, 
							  XTVFS_UTL_STAT_WRONG_DEVICE_LOCATOR, "it can't be a partition", "");

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(device_string); 

	/*** step 3 : open device for work ***/
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(device_string, XTVFS_DISK_REGION_DEVICE,
									 E_DATS_MOUNT_TYPE_NONE, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR,
					  "", "");

	/*** step 4 : check that request is valid with regard to 
	              the device region - not needed...
	***/
	
	/*** step 5 : performs the command ***/
	dats_status = DATS_PrintIdentInfo(dev_handle); 
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR,
					  "", "");

	status = XTVFS_UTL_STAT_OK ; 
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}

	return status; 
}

/*^^^^^^^^^^^^^^^^^^^^*\
  mkbadsector  Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform mkbadsector command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the relevant error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_mkbadsector(int argc, void *argv[], 
												  XTVFSUTL_COMMAND *command)
{
	DATS_STATUS			dats_status = DATS_STATUS_OK;
	XTVFS_UTL_STAT		ret_status = XTVFS_UTL_STAT_ERROR;
	MKBADSECTORS_PARAMS	params;
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	DATS_MOUNT_TYPE		mount_type = E_DATS_MOUNT_TYPE_NONE;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_mkbadsector); 

	
	/*** step 1: parse the arguments and set them in MKBADSECTORS_PARAMS struct ***/
	ret_status = xtvfsutl_prepare_mkbadsector_args(argc, argv, command->chosen_options, 
													&params);
	XERR_GO(ret_status == XTVFS_UTL_STAT_OK);
	
	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(params.device_name); 

	/*** step 3 : open device for work ***/
	if (XTVFS_DISK_REGION_DEVICE != params.p_region->area.area_type)
	{
		mount_type = E_DATS_MOUNT_TYPE_LITE;
	}
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(params.device_name, params.p_region->area.area_type,
									 mount_type, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, 
					  XTVFS_UTL_STAT_ERROR, "", "");
	
	/*** step 4 : check that request is valid with regard to the device region ***/
	ret_status = xtvfsutl_check_region_validity(dev_handle, params.p_region);
	XERR_GO(ret_status == XTVFS_UTL_STAT_OK);

	/*** step 5 : performs the command **/
	dats_status = DATS_BadSectorCreate(dev_handle, params.p_region, 
										params.percentage, params.interval, 
										params.how_many, params.echo_only, 
										xtvfsutl_report_bad_sector_create_cb, 
										&params);

	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, 
					  XTVFS_UTL_STAT_ERROR, "", "");

	ret_status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT

	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}	
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return ret_status;
}

/** @brief Parses and validates the command arguments and set them
     in MKBADSECTORS_PARAMS structure.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] chosen_options - bitmap of all the options that were 
	 included in the command line.
	@param[out] p_badsectors_params - structure containing all the data required
								  to perform mkbadsector command.
	@pre
		options have already been parsed.
*/
static XTVFS_UTL_STAT xtvfsutl_prepare_mkbadsector_args(int argc, void *argv[], 
														OPT_ID_BITMAP chosen_options, 
														MKBADSECTORS_PARAMS *p_badsectors_params)
{
	XTVFS_UTL_STAT		status = XTVFS_UTL_STAT_ERROR;
	int					region_arg = 0;
	XTVFSUTL_OPTION		*p_option;
	char				*region;
	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_mkbadsector_args); 
	
	/* 
	 after the options have been parsed, expecting exactly one 
	 argument - the region locator 
	*/
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "region locator", "make bad sector command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	/* defaults */
	p_badsectors_params->interval = 0;
	p_badsectors_params->percentage = 0;
	p_badsectors_params->how_many = DATS_MAX_SECTORS;
	p_badsectors_params->echo_only = 0;

	p_badsectors_params->chosen_options = chosen_options;

	/* check validity of combination of options */
	CHECK_AND_SET_STR(
		!((chosen_options & F_OPT_ID_INTERVAL) && (chosen_options & F_OPT_ID_PERCENT)), 
		status, XTVFS_UTL_STAT_INVALID_OPTION_COMBINATION, "interval", "percent");
	CHECK_AND_SET_STR(
		!((chosen_options & F_OPT_ID_INTERVAL) && (chosen_options & F_OPT_ID_ALL)), 
		status, XTVFS_UTL_STAT_INVALID_OPTION_COMBINATION, "interval", "all");
	CHECK_AND_SET_STR(
		!((chosen_options & F_OPT_ID_PERCENT) && (chosen_options & F_OPT_ID_ALL)), 
		status, XTVFS_UTL_STAT_INVALID_OPTION_COMBINATION, "percent", "all");
	CHECK_AND_SET_STR(
		!((chosen_options & F_OPT_ID_MAX_BAD_SECTORS) && (chosen_options & F_OPT_ID_ALL)), 
		status, XTVFS_UTL_STAT_INVALID_OPTION_COMBINATION, "max", "all");
	
	/* read the device and region_locator string */
	region = (char*)argv[region_arg];
	XDEBUG_ASSERT(region != 0);
	p_badsectors_params->p_region = &s_region;

	xtvfsutl_read_device_locator(&region, p_badsectors_params->device_name);
	
	CHECK_AND_SET_STR(region !=0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, 
						(char*)argv[region_arg], "");

	status = xtvfsutl_read_region_locator(region, &s_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);
		
	/* check options */

	/* make bad sector on all region */
	if(chosen_options & F_OPT_ID_ALL)
	{
		p_badsectors_params->how_many = s_region.num_sectors ; 

	/* make bad sector by interval - max option is required */
	}else if (chosen_options & F_OPT_ID_INTERVAL)
	{
		p_option  = xtvfsutl_find_option_by_id(F_OPT_ID_INTERVAL);
		CHECK_AND_SET_STR(xtvfsutl_verify_all_digitis(p_option->value), status, 
						XTVFS_UTL_STAT_INVALID_ARGUMENT_FOR_OPTION, 
						p_option->value, p_option->opt_string); 
		p_badsectors_params->interval = atoi(p_option->value);

		CHECK_AND_SET_STR(p_badsectors_params->chosen_options & F_OPT_ID_MAX_BAD_SECTORS, 
			status, XTVFS_UTL_STAT_MISSIMG_OPTION, "max", "" );
		
	/* make bad sector by percentage - max option is optional */
	}else if (chosen_options & F_OPT_ID_PERCENT)
	{
		p_option  = xtvfsutl_find_option_by_id(F_OPT_ID_PERCENT);
		CHECK_AND_SET_STR(xtvfsutl_verify_all_digitis(p_option->value), status, 
						XTVFS_UTL_STAT_INVALID_ARGUMENT_FOR_OPTION, 
						p_option->value, p_option->opt_string); 
		p_badsectors_params->percentage = atoi(p_option->value);
		CHECK_AND_SET_STR(p_badsectors_params->percentage >= 0 
						&& p_badsectors_params->percentage <= 100, status, 
						XTVFS_UTL_STAT_INVALID_ARGUMENT_FOR_OPTION, 
						p_option->value, p_option->opt_string);
		p_badsectors_params->how_many = 1; /* default */
		
	/* if no option set - check there is a single sector to make bad */
	}else{
		p_badsectors_params->how_many = s_region.num_sectors ; 
		CHECK_AND_SET_STR(p_badsectors_params->how_many < 2,status, 
			XTVFS_UTL_STAT_MISSIMG_OPTION, "all", "" );
	}
	/* if max was set - update how_many */
	if(chosen_options & F_OPT_ID_MAX_BAD_SECTORS)
	{		
		p_option  = xtvfsutl_find_option_by_id(F_OPT_ID_MAX_BAD_SECTORS);
		CHECK_AND_SET_STR(xtvfsutl_verify_all_digitis(p_option->value), status, 
						XTVFS_UTL_STAT_INVALID_ARGUMENT_FOR_OPTION, 
						p_option->value, p_option->opt_string); 
		p_badsectors_params->how_many = atoi(p_option->value);
	}
	if(chosen_options & F_OPT_ID_ECHO_ONLY)
	{
		p_badsectors_params->echo_only = 1;
	}

	status = XTVFS_UTL_STAT_OK;
	XDEBUG_EXIT_POINT
		
	return status;
}

/* callback - see definition in device_access_test_support.h header file */
static void xtvfsutl_report_bad_sector_create_cb(LBA lba, 
												 unsigned long area_offset, 
												 void *private_data)
{
	MKBADSECTORS_PARAMS *params = (MKBADSECTORS_PARAMS*)private_data;
	char area_name[EMAXPATH + 100] ; 

	/* get area name */
	xtvfsutl_area_type_id_to_str(&params->p_region->area, area_name);
	
	if (params->echo_only)
	{
		printf("Echo only was set (bad sector was not actually created):");
	}else{
		printf("Bad sector was created:");
	}
	printf(" area = %s, area offset = %lu, lba = "XSECTOR_FORMAT_STRING"\n",
			area_name, area_offset, lba);
}

/*^^^^^^^^^^^^^^^^^^^^*\
  scan Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform scan command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the relevant error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_scan(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	SCAN_PARAMS 		scan_params ; 
	DATS_STATUS 		dats_status = DATS_STATUS_OK; 
	XTVFS_UTL_STAT 		status = XTVFS_UTL_STAT_ERROR; 
	DATS_MOUNT_TYPE		mount_type = E_DATS_MOUNT_TYPE_NONE;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_scan); 

	/*** step 1: parse the arguments  ***/
	status = xtvfsutl_prepare_scan_args(argc, argv, command->chosen_options ,&scan_params); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(scan_params.device_name); 

	/*** step 3 : open device for work ***/
	if (XTVFS_DISK_REGION_DEVICE != scan_params.p_region->area.area_type)
	{
		mount_type = E_DATS_MOUNT_TYPE_LITE;
	}
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(scan_params.device_name, scan_params.p_region->area.area_type,
									 mount_type, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");

	/*** step 4 : check that request is valid with regard to the device region ***/
	status = xtvfsutl_check_region_validity(dev_handle, scan_params.p_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/*** step 5 : performs the command ***/
	dats_status = DATS_ScanRegionForBadSectors(dev_handle, scan_params.p_region,
											  xtvfsutl_report_bad_sector_found_cb,
											  xtvfsutl_report_slow_chunk_cb, 
											  xtvfsutl_report_progress_cb,
											  scan_params.should_fix, 
											  scan_params.should_map_part,
											  (void*)&scan_params); 

	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, 
					  XTVFS_UTL_STAT_ERROR, "", "");

	status = XTVFS_UTL_STAT_OK ; 
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return status; 
}


/** @brief Parses and validates the command arguments and set them
     in SCAN_PARAMS structure.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] chosen_options - bitmap of all the options that were 
	 included in the command line.
	@param[out] p_scan_params - structure containing all the data 
								  required to perform scan command.
	@pre
		options have already been parsed.
*/
static XTVFS_UTL_STAT xtvfsutl_prepare_scan_args(int argc, void *argv[], 
												 OPT_ID_BITMAP chosen_options, 
												 SCAN_PARAMS *p_scan_params)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	int					region_arg = 0;
	char				*region;

	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_scan_args); 
	/* 
	 after the options have been parsed, expecting exactly one 
	 argument - the region locator 
	*/
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "region locator", "scan command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	/* check options */
	if (chosen_options & F_OPT_ID_WRITE_ZERO) 
	{
		p_scan_params->should_fix = 1 ; 
	} else{
		p_scan_params->should_fix  = 0 ; 
	}

	if (chosen_options & F_OPT_ID_MAPLBA) 
	{
		p_scan_params->should_map_part = 1;  
	} else {
		p_scan_params->should_map_part = 0; 
	}

	/* read the device and region_locator string */
	region = (char*)argv[region_arg];
	XDEBUG_ASSERT(region != 0);
	p_scan_params->p_region = &s_region;

	xtvfsutl_read_device_locator(&region, p_scan_params->device_name);
	CHECK_AND_SET_STR(region !=0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, 
					(char*)argv[region_arg], "");

	status = xtvfsutl_read_region_locator(region, p_scan_params->p_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	if (p_scan_params->should_map_part)
	{
		/*  if device ares is DEV we do not perform mount while map requiers mount  - 
		     therefore they can't go together 
		 */ 
		CHECK_AND_SET_STR(p_scan_params->p_region->area.area_type!= XTVFS_DISK_REGION_DEVICE, 
						 status, XTVFS_UTL_STAT_INVALID_OPTION_FOR_AREA, 
						 "map", "DEV");
	}
	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	return status;
}


/* 
	scan callbacks - see definition in device_access_test_support.h header file 
*/
static void xtvfsutl_report_bad_sector_found_cb(LBA lba, DATS_AREA *p_area, 
												unsigned long area_offset, int is_read_verify, 
												void *private)
{
	char area_name[EMAXPATH + 100] ; 
	SCAN_PARAMS *params = (SCAN_PARAMS*)private;

	/* get area name */
	xtvfsutl_area_type_id_to_str(p_area, area_name);

	if (is_read_verify){
		printf("\nBad sector was found");
	}else{
		printf("\nRead operation failed, assuming there is bad sector near (<=)");
	}
	printf(": area = %s, area offset = %lu, lba = "XSECTOR_FORMAT_STRING". ",
			area_name, area_offset, lba); 
	if (params->should_fix){
		printf(" address was set with zero.\n");
	}else{
		printf("\n");
	}
}

static void xtvfsutl_report_slow_chunk_cb(LBA lba, int chunk_size, 
										  void *private)
{
	printf("Slow chunk in device %s, start lba = "XSECTOR_FORMAT_STRING", chunk size = %d\n",
		((SCAN_PARAMS*)private)->device_name, lba, chunk_size); 
}

static void xtvfsutl_report_progress_cb(LBA lba, int percent_left, 
										void *private_data)
{
	SCAN_PARAMS *params = (SCAN_PARAMS*)private_data;
	char area_name[EMAXPATH + 100] ; 

	/* get area name */
	xtvfsutl_area_type_id_to_str(&params->p_region->area, area_name);
	/* we use \r - so the progress will be printed to the same line but not all consoles support it */
	fprintf(stderr, "Progress report:   area = %s   current LBA = "XSECTOR_FORMAT_STRING"   work left = %3d%% \r",
			area_name, lba, percent_left); 
	fflush(stderr); /* it seemed like printf dosnt actually print until there is \n.
					    in our print we use \r - so we force the print display ourself */
	if (percent_left == 0){
		fprintf(stderr, "\nProgress report:	 end\n");
	}
}

/*^^^^^^^^^^^^^^^^^^^^*\
  xtvfsls  Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform xtvfsls command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the relevant error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_xtvfsls(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DATS_STATUS			dats_status = DATS_STATUS_OK;
	LSFILES_PARAMS		params;
	RPT_FLAGS			rpt_flags = F_RPT_NONE;
	XTVFS_UTL_STAT		ret_status = XTVFS_UTL_STAT_ERROR;
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_xtvfsls); 

	/*** step 1: parse the arguments ***/

	ret_status = xtvfsutl_prepare_xtvfsls_args(argc, argv, command->chosen_options, 
											   &params);
	XERR_GO(ret_status == XTVFS_UTL_STAT_OK);

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(params.device_name); 

	/*** step 3 : open device for work (include LITE mount for PATH area) ***/
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(params.device_name, params.p_region->area.area_type, 
									 E_DATS_MOUNT_TYPE_LITE, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, 
					  XTVFS_UTL_STAT_ERROR, "", "");
	
	/*** step 4 : check that request is valid with regard 
					to the device region - not needed ...
	***/

	/*** step 5 : performs the command ***/
	dats_status = DATS_GetFilesIndir(dev_handle, params.p_region->area.path_name, params.isRecursive,
							 xtvfsutl_report_file_cb, (void*)&rpt_flags);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, 
					  XTVFS_UTL_STAT_ERROR, "", "");

	ret_status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}


	return ret_status;
}

/** @brief Parses and validates the command arguments and set them
     in LSFILES_PARAMS structure.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] chosen_options - bitmap of all the options that were 
	 included in the command line.
	@param[out] p_xtvfsls_params - structure containing all 
								the data required to perform xtvfsls command.
	@pre
		options have already been parsed.
*/
static XTVFS_UTL_STAT xtvfsutl_prepare_xtvfsls_args(int argc, void *argv[], 
													OPT_ID_BITMAP chosen_options, 
													LSFILES_PARAMS *p_xtvfsls_params) 
{
	XTVFS_UTL_STAT		status = XTVFS_UTL_STAT_ERROR;
	int					region_arg = 0;
	char				*region;
	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_xtvfsls_args); 
	/* 
	 after the options have been parsed, expecting exactly one 
	 argument - the region locator 
	*/
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "path locator", "xtvfsls command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	if(chosen_options & F_OPT_ID_RECURSIVE)
	{
		p_xtvfsls_params->isRecursive = 1;
	}
	/* read the device and region_locator string */
	region = (char*)argv[region_arg];
	XDEBUG_ASSERT(region != 0);
	p_xtvfsls_params->p_region = &s_region;
	
	xtvfsutl_read_device_locator(&region, p_xtvfsls_params->device_name);
	CHECK_AND_SET_STR(region !=0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, 
					  (char*)argv[region_arg], "");

	status = xtvfsutl_read_region_locator(region, &s_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/* expect area_type to be PATH only */
	CHECK_AND_SET_STR(XTVFS_DISK_REGION_PATH == s_region.area.area_type, status, 
					  XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FOR_COMMAND,"PATH","xtvfsls")

	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	return status;
}


/* 
	xtvfsls callback- see definition in device_access_test_support.h header file 
*/
static void xtvfsutl_report_file_cb(char *filename, XI64* fsize, int is_dir, void *private)
{
	int				rpt_flags = *(int*)private;
	loff_t			fsize_64bit = 0;
	xtvfsFile  		handle;
	XTVFSSTATUS 	status;
		
	if (is_dir){
		printf("DIR:  ");
	}else{
		printf("FILE: ");
	}
	memcpy(&fsize_64bit, fsize, sizeof(fsize_64bit));
	printf("%15s   size(in bytes): %llu\n",filename, fsize_64bit);
	/* same callback is used for lsfiles. If lsfiles and stream file, then perform fat vs. extent analysis */
	if ((NULL != strstr(".STR",filename)) && (rpt_flags == F_RPT_FAT_EXT)) {
		status = XFS_Open(filename, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle);
		if(XTVFS_SUCCEED == status){
			FatChainExtentCompare(handle, 1);
			XTVFS_Close(handle);
		}
	}
}


/*^^^^^^^^^^^^^^^^^^^^*\
  maplba  Command Handler 
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform maplba command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments and also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the fit error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_maplba(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DATS_STATUS			dats_status = DATS_STATUS_OK;
	XTVFS_UTL_STAT		ret_status = XTVFS_UTL_STAT_ERROR;
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	DATS_AREA 			area;
	unsigned long  		area_offset;
	LBA					lba;
	char area_name[EMAXPATH + 100] ; 
	char	*device_string;
	char	*lba_string;
	

	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_maplba); 

	/*** step 1: parse the arguments ***/

	/* expecting exactly two argument - the device locator and the lba*/
	CHECK_AND_SET_STR(argc >= 2, ret_status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "lba or device locator", "maplba command");
	CHECK_AND_SET_STR(argc <= 2, ret_status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	lba_string = (char*)argv[0];
	device_string = (char*)argv[1];
	
	CHECK_AND_SET_STR(xtvfsutl_verify_all_digitis(lba_string), ret_status, 
						  XTVFS_UTL_STAT_WRONG_LBA_TO_MAP, "", "");
	CHECK_AND_SET_STR(xtvfsutl_is_partition(device_string), ret_status, 
							  XTVFS_UTL_STAT_WRONG_DEVICE_LOCATOR, "it must be a partition", "");

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(device_string); 

	/*** step 3 : open device for work ***/
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(device_string, XTVFS_DISK_REGION_PARTITION,
									 E_DATS_MOUNT_TYPE_LITE, &dev_handle);

	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, XTVFS_UTL_STAT_ERROR, "", "");
	
	/*** step 4 : check that request is valid with regard to the device region.  no need***/
	
	/*** step 5 : performs the command ***/
	lba = atoi(lba_string);
	dats_status = DATS_MapLbaToRegion(dev_handle, lba, &area, &area_offset);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, XTVFS_UTL_STAT_ERROR, "", "");

	/* get area name */
	xtvfsutl_area_type_id_to_str(&area, area_name);

	/* display result */
	printf("LBA "XSECTOR_FORMAT_STRING" is mapped to: area = %s, area offset = %lu \n", lba, area_name, area_offset);
	
	ret_status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return ret_status;
}


/*^^^^^^^^^^^^^^^^^^^^*\
  mapregion Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform mapregion command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the relevant error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_mapregion(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	GENERAL_PARAMS 		mapregion_params ; 
	DATS_STATUS 		dats_status = DATS_STATUS_OK; 
	XTVFS_UTL_STAT		status = XTVFS_UTL_STAT_ERROR; 
	DATS_MOUNT_TYPE 	mount_type = E_DATS_MOUNT_TYPE_NONE;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_mapregion); 

	/*** step 1: parse the arguments  ***/
	status = xtvfsutl_prepare_mapregion_args(argc, argv, command->chosen_options ,&mapregion_params); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(mapregion_params.device_name); 

	/*** step 3 : open device for work ***/
	if (XTVFS_DISK_REGION_DEVICE != mapregion_params.p_region->area.area_type)
	{
		mount_type = E_DATS_MOUNT_TYPE_LITE;
	}
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(mapregion_params.device_name, mapregion_params.p_region->area.area_type,
									 mount_type, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");

	/*** step 4 : check that request is valid with regard to the device region ***/
	status = xtvfsutl_check_region_validity(dev_handle, mapregion_params.p_region); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/*** step 5 : performs the command ***/
	dats_status = DATS_OperateOnChunk(dev_handle, mapregion_params.p_region, xtvfsutl_report_chunk_cb, 
								  	  E_DATS_CHUNK_OPERATE_MAPREGION, (void*)&mapregion_params);

	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, 
					  XTVFS_UTL_STAT_ERROR, "", "");

	status = XTVFS_UTL_STAT_OK ; 
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return status; 
}



/** @brief Parses and validates the command arguments and set them
     in GENERAL_PARAMS structure.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] chosen_options - bitmap of all the options that were 
	 included in the command line.
	@param[out] p_mapregion_params - structure containing all the data 
								  required to perform scan command.
	@pre
		options have already been parsed.
*/
static XTVFS_UTL_STAT xtvfsutl_prepare_mapregion_args(int argc, void *argv[], 
												 OPT_ID_BITMAP chosen_options, 
												 GENERAL_PARAMS *p_mapregion_params)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	int 				region_arg = 0;
	char				*region;

	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_mapregion_args); 
	/* 
	 after the options have been parsed, expecting exactly one 
	 argument - the region locator 
	*/
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "region locator", "mapregion command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	/* read the device and region_locator string */
	region = (char*)argv[region_arg];
	XDEBUG_ASSERT(region != 0);
	p_mapregion_params->p_region = &s_region;

	xtvfsutl_read_device_locator(&region, p_mapregion_params->device_name);
	CHECK_AND_SET_STR(region !=0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, 
					(char*)argv[region_arg], "");

	status = xtvfsutl_read_region_locator(region, p_mapregion_params->p_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	return status;
}

static void xtvfsutl_report_chunk_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
										  void *private)
{
	SCAN_PARAMS *params = (SCAN_PARAMS*)private;
	char area_name[EMAXPATH + 100] ; 

	/* get area name */
	xtvfsutl_area_type_id_to_str(&params->p_region->area, area_name);
	
	printf("Map region: area = %s, area offset = %lu, lba = "XSECTOR_FORMAT_STRING", count = %lu\n",
			area_name, area_offset, start_lba, count);
			
}



/*^^^^^^^^^^^^^^^^^^^^*\
  wipe Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform wipe command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the relevant error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_wipe(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	GENERAL_PARAMS 		wipe_params ; 
	DATS_STATUS 		dats_status = DATS_STATUS_OK; 
	XTVFS_UTL_STAT 		status = XTVFS_UTL_STAT_ERROR; 
	DATS_MOUNT_TYPE		mount_type = E_DATS_MOUNT_TYPE_NONE;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_wipe); 

	/*** step 1: parse the arguments  ***/
	status = xtvfsutl_prepare_wipe_args(argc, argv, command->chosen_options ,&wipe_params); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(wipe_params.device_name); 

	/*** step 3 : open device for work ***/
	if (XTVFS_DISK_REGION_DEVICE != wipe_params.p_region->area.area_type)
	{
		mount_type = E_DATS_MOUNT_TYPE_LITE;
	}
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(wipe_params.device_name, wipe_params.p_region->area.area_type,
									 mount_type, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");

	/*** step 4 : check that request is valid with regard to the device region ***/
	status = xtvfsutl_check_region_validity(dev_handle, wipe_params.p_region); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/*** step 5 : performs the command ***/
	dats_status = DATS_OperateOnChunk(dev_handle, wipe_params.p_region, xtvfsutl_report_wipe_cb, 
								  	  E_DATS_CHUNK_OPERATE_WIPE, (void*)&wipe_params);

	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, 
					  XTVFS_UTL_STAT_ERROR, "", "");

	status = XTVFS_UTL_STAT_OK ; 
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return status; 
}


/** @brief Parses and validates the command arguments and set them
     in GENERAL_PARAMS structure.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first(process name)
	 and second(command name) arguments. Also not including all option 
	 arguments (arguments starting with '-') and arguments holding the 
	 information for the options.
	@param[in] chosen_options - bitmap of all the options that were 
	 included in the command line.
	@param[out] p_scan_params - structure containing all the data 
								  required to perform scan command.
	@pre
		options have already been parsed.
*/
static XTVFS_UTL_STAT xtvfsutl_prepare_wipe_args(int argc, void *argv[], 
												 OPT_ID_BITMAP chosen_options, 
												 GENERAL_PARAMS *p_wipe_params)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	int					region_arg = 0;
	char				*region;

	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_wipe_args); 
	/* 
	 after the options have been parsed, expecting exactly one 
	 argument - the region locator 
	*/
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "region locator", "wipe command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	/* read the device and region_locator string */
	region = (char*)argv[region_arg];
	XDEBUG_ASSERT(region != 0);
	p_wipe_params->p_region = &s_region;

	xtvfsutl_read_device_locator(&region, p_wipe_params->device_name);
	CHECK_AND_SET_STR(region !=0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, 
					(char*)argv[region_arg], "");

	status = xtvfsutl_read_region_locator(region, p_wipe_params->p_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	return status;
}


/* 
	wipe callback- see definition in device_access_test_support.h header file 
*/
static void xtvfsutl_report_wipe_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
										  void *private)
{
	GENERAL_PARAMS *params = (GENERAL_PARAMS*)private;
	char area_name[EMAXPATH + 100] ; 

	/* get area name */
	xtvfsutl_area_type_id_to_str(&params->p_region->area, area_name);
	
	printf("Wipe area = %s, area offset = %lu, lba = "XSECTOR_FORMAT_STRING", count = %lu\n",
			area_name, area_offset, start_lba, count);
}


/*^^^^^^^^^^^^^^^^^^^^*\
  spindown  Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform ident command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments and also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the fit error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_spindown(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	DATS_STATUS 		dats_status = DATS_STATUS_OK; 
	XTVFS_UTL_STAT 		status = XTVFS_UTL_STAT_ERROR; 
	char 				*device_string;
	XTV_POWER_STATE 	spindown_type;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_spindown); 

	/*** step 1: parse the arguments ***/

	/* expecting exactly two argument - spindown type and the device locator	*/
	CHECK_AND_SET_STR(argc >= 2, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "power state or/and device locator", "spindown command");
	CHECK_AND_SET_STR(argc <= 2, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	spindown_type = xtvfsutl_power_state_str_to_id((char*)argv[0]);
	CHECK_AND_SET_STR(spindown_type != E_XTV_POWER_STATE_ERROR, status, 
							  XTVFS_UTL_STAT_WRONG_POWER_STATE, "", "");
	device_string = (char*)argv[1];
	CHECK_AND_SET_STR(!xtvfsutl_is_partition(device_string), status, 
							  XTVFS_UTL_STAT_WRONG_DEVICE_LOCATOR, "it can't be a partition", "");

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(device_string); 

	/*** step 3 : open device for work ***/
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(device_string, XTVFS_DISK_REGION_DEVICE,
									 E_DATS_MOUNT_TYPE_NONE, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR,
					  "", "");

	/*** step 4 : check that request is valid with regard to 
	              the device region - not needed...
	***/
	
	/*** step 5 : performs the command ***/
	
	dats_status = DATS_SpinDown(dev_handle, spindown_type); 
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR,
					  "", "");

	status = XTVFS_UTL_STAT_OK ; 
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}

	return status; 
}



/*^^^^^^^^^^^^^^^^^^^^*\
  freespace  Command Handler
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform ident command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments and also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the fit error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_freespace(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	DATS_STATUS 		dats_status = DATS_STATUS_OK; 
	XTVFS_UTL_STAT 		status = XTVFS_UTL_STAT_ERROR; 
	char 				*device_string;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_freespace); 

	/*** step 1: parse the arguments ***/

	/* expecting exactly one argument - the device locator	*/
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, 
					  "device locator", "freespace command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	device_string = (char*)argv[0];

	CHECK_AND_SET_STR(xtvfsutl_is_partition(device_string), status, 
							  XTVFS_UTL_STAT_WRONG_DEVICE_LOCATOR, "it must be a partition", "");

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(device_string); 

	/*** step 3 : open device for work ***/
	dats_status = DATS_STATUS_ERROR;
	dats_status = DATS_DevicePrepare(device_string, XTVFS_DISK_REGION_PARTITION,
									 E_DATS_MOUNT_TYPE_LITE, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR,
					  "", "");

	/*** step 4 : check that request is valid with regard to 
	              the device region - not needed...
	***/
	
	/*** step 5 : performs the command ***/
	dats_status = DATS_PrintFreeSpace(dev_handle); 
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR,
					  "", "");

	status = XTVFS_UTL_STAT_OK ; 
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}

	return status; 
}



/*^^^^^^^^^^^^^^^^^^^^*\
  lsfiles  Command Handler  - not supported
\*^^^^^^^^^^^^^^^^^^^^*/


/** @brief Perform lsfiles command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments and also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the fit error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_lsfiles(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DATS_STATUS			dats_status = DATS_STATUS_ERROR;
	RPT_FLAGS			rpt_flags = F_RPT_FAT_EXT;

	LSFILES_PARAMS		params;
	XTVFS_UTL_STAT		ret_status = XTVFS_UTL_STAT_ERROR;
	DEVICE_HANDLE		dev_handle = INVALID_DEVICE_HANDLE;
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_lsfiles); 

	/*** step 1: parse the arguments ***/

	ret_status = xtvfsutl_prepare_lsfiles_args(argc, argv, command->chosen_options, &params);
	XERR_GO(ret_status == XTVFS_UTL_STAT_OK);

	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(params.device_name); 

	/*** step 3 : open device for work ***/
	dats_status = DATS_DevicePrepare(params.device_name, params.p_region->area.area_type, 
									 E_DATS_MOUNT_TYPE_LITE, &dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, XTVFS_UTL_STAT_ERROR, "", "");

	/*** step 4 : check that request is valid with regard to the device region - no needed...***/
	
	/*** step 5 : performs the command ***/
	dats_status = DATS_ListFilesInPath(dev_handle, params.p_region, params.isRecursive , 
									   xtvfsutl_report_file_cb, (void*)&rpt_flags);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, XTVFS_UTL_STAT_ERROR, "", "");


	ret_status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}


	return ret_status;
}

/** @brief Parses and validates the command arguments and set them in LSFILES_PARAMS structure

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments. Also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	@param[in] chosen_options - bitmap of all the options that were included in the command line.
	@param[out] pLsfiles_params - structure containing all the data required to perform lsfiles command.

		
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_prepare_lsfiles_args(int argc, void *argv[], OPT_ID_BITMAP chosen_options, LSFILES_PARAMS *pLsfiles_params) 
{
	XTVFS_UTL_STAT		status = XTVFS_UTL_STAT_ERROR;
	int					region_arg = 0;
	char				*region;
	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_lsfiles_args); 
	/* after the options have been parsed, expecting exactly one argument - the region locator */
	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, "path locator", "lsfiles command");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	/*** step 1: deal with the options ***/

	pLsfiles_params->isRecursive = 0;

	if(chosen_options & F_OPT_ID_RECURSIVE)
	{
		pLsfiles_params->isRecursive = 1;
	}
	if(chosen_options & F_OPT_ID_VERBOSE)
	{
		DATS_SetVerbose(1);
		printf("===== verbose ========\n");
	}
	else
	{
		DATS_SetVerbose(0);
	}

	/*** step 2: deal with the device and region locator ***/

	region = (char*)argv[region_arg];
	XDEBUG_ASSERT(region != 0);
	pLsfiles_params->p_region = &s_region;

	/* read the device string */	
	xtvfsutl_read_device_locator(&region, pLsfiles_params->device_name);

	CHECK_AND_SET_STR(region !=0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, (char*)argv[region_arg], "");

	status = xtvfsutl_read_region_locator(region, &s_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	CHECK_AND_SET_STR(XTVFS_DISK_REGION_PATH == s_region.area.area_type,status,
					  XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FOR_COMMAND,"PATH","lsfiles")

	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	return status;
}


/*^^^^^^^^^^^^^^^^^^^^*\
  copy  Command Handler - not supported 
\*^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform copy command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments and also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	@param[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the fit error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_handle_copy(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE	dev_handle = INVALID_DEVICE_HANDLE;
	COPY_PARAMS copy_params ; 
	DATS_STATUS dats_status = DATS_STATUS_ERROR; 
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 

	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_copy); 

	/*** step 1: parse the arguments ***/
	status = xtvfsutl_prepare_copy_args(argc, argv, command->chosen_options ,&copy_params); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);
	
	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(copy_params.device_name); 

	/*** step 3 : open device for work ***/

	dats_status = DATS_DevicePrepare(copy_params.device_name, XTVFS_DISK_REGION_PATH, 
								E_DATS_MOUNT_TYPE_LITE,&dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");

	/*** step 4 : check that request is valid with regard to the device region ***/
	if (copy_params.p_region_source->area.area_type == XTVFS_DISK_REGION_PATH){
		status = xtvfsutl_check_region_validity(dev_handle, copy_params.p_region_source);
		XERR_GO(status == XTVFS_UTL_STAT_OK);
	}

	/*** step 5 : performs the command ***/
	dats_status = DATS_Copy(dev_handle, copy_params.isRecursive, copy_params.p_region_source, copy_params.p_region_target); 

	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");
	
	status = XTVFS_UTL_STAT_OK ; 
		
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return status; 
}

static XTVFS_UTL_STAT xtvfsutl_prepare_copy_args(int argc, void *argv[], 
			OPT_ID_BITMAP chosen_options, COPY_PARAMS *copy_params)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	int					i;
	char				*region;
	unsigned long		direction;

	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_copy_args); 

	CHECK_AND_SET_STR(argc >= 3, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, "", 
					"copy command. should be 3: <direction> <source> <target>");
	CHECK_AND_SET_STR(argc <= 3, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	/* get direction arg */
	CHECK_AND_SET_STR(xtvfsutl_verify_all_digitis((char*)argv[0]), status, 
							  XTVFS_UTL_STAT_INVALID_OPTION, argv[0], "copy command");
	direction = atoi((char*)argv[0]);
	CHECK_AND_SET_STR( (direction >= 0) && (direction <= 3), status, 
							  XTVFS_UTL_STAT_INVALID_OPTION, argv[0], "copy command. can one of 0-2");
	/* when set, isRecursive is indicating a copy operation of a directory */
	copy_params->isRecursive = 0;
	if(chosen_options & F_OPT_ID_RECURSIVE)
	{
		copy_params->isRecursive = 1;
	}
	/* get the source and target files according to direction */
	copy_params->device_name[0] = 0;
	for (i = 0;i<(argc - 1); i++)
	{
		region = (char*)argv[i + 1];
		XDEBUG_ASSERT(region != 0);

		if (((i == 0)&&(direction == 2))/* source is a native path */
			|| ((i == 1)&&(direction == 1))){ /* destination is a native path */
			s_region_copy[i].area.area_type = XTVFS_DISK_REGION_UNDEF;
			strcpy(s_region_copy[i].area.path_name,region);
			s_region_copy[i].offset = 0;
			s_region_copy[i].num_sectors = DATS_MAX_SECTORS;
		}else{ /* xtvfs path */
			/* read the device string */	
			xtvfsutl_read_device_locator(&region, copy_params->device_name);
			CHECK_AND_SET_STR(region != 0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, region, "");
			/* get the region locater */
			status = xtvfsutl_read_region_locator(region, &s_region_copy[i]);
			XERR_GO(status == XTVFS_UTL_STAT_OK);
			/* expect area_type to be PATH only */
			CHECK_AND_SET_STR(XTVFS_DISK_REGION_PATH == s_region_copy[i].area.area_type, status, 
					  XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FOR_COMMAND,"PATH","copy")
		}
	} 
	copy_params->p_region_source = &s_region_copy[0];
	copy_params->p_region_target = &s_region_copy[1];
	
	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT
	return status;
}

/*^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^*\
  make directory  Command Handler - supported 
\*^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^*/

/** @brief Perform directory creation command.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments not including the first (process name) and second (command name)
	arguments and also not including all option arguments (arguments starting with '-') and arguments
	holding the information for the options.
	chosen_options[in] - bitmap of options expected (matching the specified command)
	@dir_params[in] command - Object containing the information about the command.

	@return
		XTVFS_UTL_STAT_OK upon success else the fit error message
	@pre
		options have already been parsed.

*/
static XTVFS_UTL_STAT xtvfsutl_prepare_makedir_args(int argc, void *argv[],
					OPT_ID_BITMAP chosen_options, DIR_PARAMS *dir_params)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	char				*region;

	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_makedir_args); 

	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, "", 
		"makedir command. should be 1: <direction/directoryname>");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");

	dir_params->device_name[0] = 0;
	region = (char*)argv[0];

	XDEBUG_ASSERT(region != 0);	
	xtvfsutl_read_device_locator(&region, dir_params->device_name);
	CHECK_AND_SET_STR(region != 0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, region, "");
	/* get the region locater */
	status = xtvfsutl_read_region_locator(region, &s_region);
	XERR_GO(status == XTVFS_UTL_STAT_OK);	
	
	/* expect area_type to be PATH only */
	CHECK_AND_SET_STR(XTVFS_DISK_REGION_PATH == s_region.area.area_type, status, 
		XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FOR_COMMAND,"PATH","copy"); 
	
	dir_params->p_region_source = &s_region;
	status = XTVFS_UTL_STAT_OK;
	XDEBUG_EXIT_POINT
		return status;
}

/******************************************************************************************/
static XTVFS_UTL_STAT xtvfsutl_handle_makedir(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{
	DEVICE_HANDLE	dev_handle = INVALID_DEVICE_HANDLE;
	DIR_PARAMS dir_params ; 
	DATS_STATUS dats_status = DATS_STATUS_ERROR; 
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	char region[EMAXPATH] = {0};
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_makedir); 
	
	/*** step 1: parse the arguments ***/
	status = xtvfsutl_prepare_makedir_args(argc, argv, command->chosen_options ,&dir_params); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);
	
	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(dir_params.device_name); 

	/*** step 3 : open device for work ***/
	dats_status = DATS_DevicePrepare(dir_params.device_name, XTVFS_DISK_REGION_PATH, 
								E_DATS_MOUNT_TYPE_LITE,&dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");
	xtvfsutl_dir_name_extractor(region, dir_params.p_region_source->area.path_name);
	
	/*** step 4 : check that request is valid with regard to the device region ***/
	if (dir_params.p_region_source->area.area_type == XTVFS_DISK_REGION_PATH){
		status = xtvfsutl_check_region_validity(dev_handle, dir_params.p_region_source);
		XERR_GO(status == XTVFS_UTL_STAT_OK);
	}
	strcat(dir_params.p_region_source->area.path_name, region);
	
	/*** step 5 : performs the command ***/
	dats_status = DATS_MakeDir(dev_handle, dir_params.p_region_source);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");
	status = XTVFS_UTL_STAT_OK ; 
		
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return status; 
}

/*^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^*\
  remove directory  Command Handler - supported 
\*^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^*/

/**********************************************************************************/
static XTVFS_UTL_STAT xtvfsutl_prepare_removedir_args(int argc, void *argv[],	
					OPT_ID_BITMAP chosen_options, DIR_PARAMS *dir_params)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	char				*region;

	XDEBUG_DEFINE_FUNC(xtvfsutl_prepare_removedir_args); 

	CHECK_AND_SET_STR(argc >= 1, status, XTVFS_UTL_STAT_MISSING_ARGUMENT, "", 
		"remove command. should be 1: <direction/directory name>");
	CHECK_AND_SET_STR(argc <= 1, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");	
	dir_params->device_name[0] = 0;
	region = (char*)argv[0];
	XDEBUG_ASSERT(region != 0);	
	xtvfsutl_read_device_locator(&region, dir_params->device_name);
	CHECK_AND_SET_STR(region != 0, status, XTVFS_UTL_STAT_MISSING_REGION_AFTER_DEVICE, region, "");

	/* get the region locater */
	status = xtvfsutl_read_region_locator(region, &s_region);	
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	/* expect area_type to be PATH only */
	CHECK_AND_SET_STR(XTVFS_DISK_REGION_PATH == s_region.area.area_type, status, 
		XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FOR_COMMAND,"PATH","copy"); 	
	dir_params->p_region_source = &s_region;	
	status = XTVFS_UTL_STAT_OK;
	XDEBUG_EXIT_POINT
		return status;
}

/*********************************************************************************/
static XTVFS_UTL_STAT xtvfsutl_handle_removedir(int argc, void *argv[], XTVFSUTL_COMMAND *command)
{

	DEVICE_HANDLE	dev_handle = INVALID_DEVICE_HANDLE;
	DIR_PARAMS dir_params ; 
	DATS_STATUS dats_status = DATS_STATUS_ERROR; 
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR; 
	char region[EMAXPATH] = {0};
	XDEBUG_DEFINE_FUNC(xtvfsutl_handle_removedir); 
	
	/*** step 1: parse the arguments ***/
	status = xtvfsutl_prepare_removedir_args(argc, argv, command->chosen_options ,&dir_params); 
	XERR_GO(status == XTVFS_UTL_STAT_OK);
	
	/*** step 2: needed for PC (windows) ***/
	xtvfsutl_prepare_system_to_address_correct_device(dir_params.device_name); 

	/*** step 3 : open device for work ***/
	dats_status = DATS_DevicePrepare(dir_params.device_name, XTVFS_DISK_REGION_PATH, 
								E_DATS_MOUNT_TYPE_LITE,&dev_handle);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");
	xtvfsutl_dir_name_extractor(region, dir_params.p_region_source->area.path_name);

	/*** step 4 : check that request is valid with regard to the device region ***/
	if (dir_params.p_region_source->area.area_type == XTVFS_DISK_REGION_PATH){
		status = xtvfsutl_check_region_validity(dev_handle, dir_params.p_region_source);
		XERR_GO(status == XTVFS_UTL_STAT_OK);
	}	
	strcat(dir_params.p_region_source->area.path_name, region);
	
	/*** step 5 : performs the command ***/
	dats_status = DATS_RemoveDir(dev_handle, dir_params.p_region_source);
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, status, XTVFS_UTL_STAT_ERROR, "", "");
	status = XTVFS_UTL_STAT_OK ; 
		
XDEBUG_EXIT_POINT
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	if (dev_handle != INVALID_DEVICE_HANDLE)
	{
		/*** step 6 : close device***/
		dats_status = DATS_DeviceRelease(dev_handle);
		XDEBUG_ASSERT(dats_status == DATS_STATUS_OK);
	}
	return status; 
}


/*****************************************************************************\
  Command Parsing
\*****************************************************************************/

/** @brief the region locator format is:
		   device_locator:area_type[:path][:offset:{num_sectors|END_AREA}]
		   in case [:offset:{num_sectors|END_AREA}] was set we check that 
		   the offset+number of sectors is not out of range of the area.
		    cases which are problematic:
			   1. offset is bigger than area size-1 
			   2. size is bigger than area size - offset-1
   
	@param[in] dev_handle -the device handle
	@param[in] p_region -the region to be checked
*/
static XTVFS_UTL_STAT xtvfsutl_check_region_validity(DEVICE_HANDLE dev_handle, 
													 DATS_REGION *p_region){

	DATS_STATUS		dats_status = DATS_STATUS_ERROR;
	XTVFS_UTL_STAT	ret_status = XTVFS_UTL_STAT_ERROR;
	unsigned long	area_size;
	int				within_range = 0;
	/* must be static since used by CHECK_AND_SET_STR*/
	static char			itoabuf1[12];
	static char			itoabuf2[12];
	XDEBUG_DEFINE_FUNC(xtvfsutl_check_region_validity); 
	
	dats_status = DATS_GetAreaSizeInSec(dev_handle, &(p_region->area), &area_size);
	if (dats_status != DATS_STATUS_OK){
		xtvfsutl_print_dats_error_message(dats_status);
	}
	CHECK_AND_SET_STR(dats_status == DATS_STATUS_OK, ret_status, XTVFS_UTL_STAT_ERROR, "", "");

	/* check that range is within the area */

	/* offset was set with END_AREA or offset wasn't set (offset = 0) */ 
	if (p_region->num_sectors == DATS_MAX_SECTORS) 
	{
		within_range = (area_size >= p_region->offset);
	}
	else /* offset was set with num_sectors */ 
	{
		within_range = (area_size >= p_region->offset + p_region->num_sectors);
	}
	CHECK_AND_SET_STR(within_range, ret_status, XTVFS_UTL_STAT_RANGE_OUT_OF_AREA,
			xtvfsutl_itoa_dec(p_region->offset, itoabuf1), 
			xtvfsutl_itoa_dec(p_region->num_sectors, itoabuf2) );

	ret_status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT

	return ret_status;
}

/** @brief Find XTVFSUTL_COMMAND by name

	@param[in] cmd_name - command name (second argument of the command line)

	@return 
		Valid XTVFSUTL_COMMAND object if match found.
		NULL if match not found.
*/
static XTVFSUTL_COMMAND * xtvfsutl_get_command(char *cmd_name)
{
	int i = 0;
	int num_commands = sizeof(s_xtvfsutl_commands) / sizeof(XTVFSUTL_COMMAND);
	for(i=0;i<num_commands; i++)
		{
		if (strcmp(s_xtvfsutl_commands[i].command_name, cmd_name) == 0)
		{
			break;
		}
	}
	return (i<num_commands) ? &s_xtvfsutl_commands[i] : 0;
}

/*****************************************************************************\
  Option Parsing Functions
\*****************************************************************************/

/** @brief	Reads all options (argument preceded by '-' ) and updates s_xtvfsutl_options accordingly.
			Updates s_non_option_argv and s_non_option_argc to hold only the non-option arguments.

	@param[in] argc - number of arguments.
	@param[in] argv - arguments.
	@param[in] allowed_options - bitmap of options expected (matching the specified command)
	@param[out] p_chosen_options - bitmap representing options that were parsed.
	@param[out] last_arg - index of last argument within argv that had an option format 
	(preceded by '-'),even if not successfully read (this value is relevant for error cases). 
				

	@return 
		XTVFS_UTL_STAT_UNKOWN_OPTION - argument preceded by '-' is not recognized.
		XTVFS_UTL_STAT_INVALID_OPTION - argument does not appear in allowed_options.
		XTVFS_UTL_STAT_MISSING_ARGUMENT_FOR_OPTION - option that requires an argument 
		was last in argument list passed to this function.

*/
static XTVFS_UTL_STAT xtvfsutl_read_strip_options(int argc, void *argv[], OPT_ID_BITMAP allowed_options, OPT_ID_BITMAP *p_chosen_options)
{
	XTVFS_UTL_STAT		status = XTVFS_UTL_STAT_ERROR;
	int					i = 0;
	XTVFSUTL_OPTION		*current_option = 0;
	char				*name;
    XDEBUG_DEFINE_FUNC(xtvfsutl_read_strip_options);
	*p_chosen_options = 0;
	for(i=0;i<argc;i++)
	{
		name = xtvfsutl_if_option_get_it(argv[i]);
		if (name) { /* argument has the format of an option */
			current_option = xtvfsutl_find_option_by_name(name);
			CHECK_AND_SET_STR(current_option != 0, status, XTVFS_UTL_STAT_UNKOWN_OPTION, argv[i], "");
			CHECK_AND_SET_STR(current_option->id & allowed_options, status, XTVFS_UTL_STAT_INVALID_OPTION, argv[i], argv[1]);
			*p_chosen_options |= current_option->id;
			if (current_option->arg_required == 1) /* option requires argument */
			{
				CHECK_AND_SET_STR(i+1<argc,status, XTVFS_UTL_STAT_MISSING_ARGUMENT_FOR_OPTION, argv[i], "");
				i++;
				current_option->value = (char*)argv[i];
			}
		}
		else /* this argument is not an option. update list of non-option arguments  */
		{
			CHECK_AND_SET_STR(s_non_option_argc < MAX_NON_OPTION_ARGS, status, XTVFS_UTL_STAT_TOO_MANY_ARGUMENTS, "", "");
			s_non_option_argv[s_non_option_argc] = argv[i];
			s_non_option_argc++;
		}
	}

	status = XTVFS_UTL_STAT_OK;
XDEBUG_EXIT_POINT

	return status;
}


/** @brief	finds an option object (XTVFSUTL_OPTION) by name from the list 
			of pre-defined options (s_xtvfsutl_options).

	@param[in] name - name of option, without the hyphen (-)

	@return 
		Valid XTVFSUTL_OPTION object if match found
		NULL if match not found.

*/
static XTVFSUTL_OPTION*	xtvfsutl_find_option_by_name(char *name)
{
	int i;
	int num_options = sizeof(s_xtvfsutl_options) / sizeof (XTVFSUTL_OPTION);
	for(i = 0; i<num_options; i++)
	{
		if(strcmp(s_xtvfsutl_options[i].opt_string, name) == 0)
		{
			break;
		}
	}
	return (i < num_options) ? &s_xtvfsutl_options[i] : 0;
}

/** @brief	finds an option object (XTVFSUTL_OPTION) by id.

	@param[in] id - OPT_ID of the option

	@return XTVFSUTL_OPTION object

	This call is not expected to fail. Id is always expected to be valid.

*/
static XTVFSUTL_OPTION*	xtvfsutl_find_option_by_id(OPT_ID id)
{
	int i;
	int num_options = sizeof(s_xtvfsutl_options) / sizeof (XTVFSUTL_OPTION);
	for(i = 0; i<num_options; i++)
	{
		if(s_xtvfsutl_options[i].id == id)
		{
			break;
		}
	}
	XDEBUG_ASSERT(i < num_options);
	
	return &s_xtvfsutl_options[i];
}

/** @brief Checks if the argument conforms to the format of options (i.e. begins with a hyphen)
			If it is, returns the name of the option stripped off the hyphen. Else returns NULL.

	@param[in] arg - argument to check

	@return
		name of option if it is an option
		NULL if this argument is not an option.
*/
static char* xtvfsutl_if_option_get_it(void *arg)
{
	char * name = (char*)arg;
	if (name[0] == '-') {
		name++;
	}
	else {
		name = 0;
	}
	return name;
}

/*****************************************************************************\
  Locator Parsing Functions
\*****************************************************************************/

/*	Background and implementation notes:
	
	The XTVFS UTILS command line interface defines the concept of locators.
	The following locators are defined:
	
	Device Locator
	==============
	Device Locator identifies an HDD device.
	Device Located is represented by a string identifying the device (e.g. "/dev/sda1").


	Area Locator
	============
	
	Area Locator is an area within a device. For example, the first data FAT or the 
	Boot Sector in the XTVFS partition, or the MBR of the entire disk.

	The Area Locator is represented by a string of the following format:
		"Device Locator:AREA_TYPE[:path]" where:
		- "Device Locator" is a string as defined above.
		- "AREA_TYPE" is a string included in a list of possible area types.
		   The list of area types strings exist in the s_area_types array.
		- The optional [:path] is relevant only where the area type is PATH.

 		Examples:
		- /dev/sda1:FAT2
		- /dev/hda:MBR


  	Path Locator
	============
	A path locator is a special case of Area Locator where the area type is PATH.
	As mentioned above regarding Area Locator, in this case the path has to be specified.

		Examples:
		- /dev/hda:PATH:\R1\STREAM.STR
		- /dev/sda1:PATH:\

	Region Locator
	==============
	A region locator represents a contiguous portion of an area. 
	The portion is defined by offset and number of sectors.

	The representation of a Region Locator is as follows;
	"area locator[:offset:{num_sectors|END_AREA}]"

		Examples:
		- /dev/sda1:FAT2			- represents the entire FAT copy on /dev/sda1
		- /dev/sda1:FAT2:3:5		- represents sectors 3-7 in the FAT copy
		- /dev/sda1:PATH:\R1\STREAM.STR:4:1 - sector 4 in the given file 


	Recursive Parsing
	=================
	The locators above are defined recursively (the definition of area relies 
	on device and the definition of region relies on area).

	The implementation of the parsing functions is also recursive. Every higher layer
	passes the string to a lower layer for parsing. The lower layer returns a string
	stripped off the data it consumed.


*/

/** @brief parse a Region Locator.

	

	@param[in] locator_string - string representing the region locator (see definition above)
	@param[out] p_region - parsed locator

	@return
		XTVFS_UTL_STAT_OK on success
		XTVFS_UTL_STAT_WRONG_REGION_OFFSET_FORMAT on failure

*/
static XTVFS_UTL_STAT xtvfsutl_read_region_locator(char *locator_string, DATS_REGION *p_region)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR;
	char *token = locator_string;
	static char offset_buffer[MAX_OFFSET_LENGTH]; /* Used to preserve the offset:size part, for error messages. 
													Must be static because CHECK_AND_SET_STR copies pointers and not strings. */
    XDEBUG_DEFINE_FUNC(xtvfsutl_read_region_locator);
	p_region->num_sectors = DATS_MAX_SECTORS;
	p_region->offset = 0;

	/* token is passed as an input/output parameter. It passes the string for the entire 
	area and returns as a pointer to what's left after the area locator part has been read. */
	status = xtvfsutl_read_area_locator(&token, &p_region->area);
	XERR_GO(status == XTVFS_UTL_STAT_OK);

	if (token) /* the area has been read and there more. The rest should be the offset 
					number of sectors. It should look like either "3:6" or "3:END_AREA" */
	{
		strncpy(offset_buffer, token, MAX_OFFSET_LENGTH);
		offset_buffer[MAX_OFFSET_LENGTH-1]=0;

		/* get offset*/
		token = strtok(token, ":");
		CHECK_AND_SET_STR(token && xtvfsutl_verify_all_digitis(token), status, XTVFS_UTL_STAT_WRONG_REGION_OFFSET_FORMAT, offset_buffer, "");
		p_region->offset = atoi(token);

		/* get number of sectors */
		token = strtok(0, ":");
		CHECK_AND_SET_STR(token, status, XTVFS_UTL_STAT_WRONG_REGION_OFFSET_FORMAT, offset_buffer, "");
		
		if (strcmp(token, "END_AREA") == 0)
		{
			p_region->num_sectors = DATS_MAX_SECTORS;
		} 
		else
		{
			CHECK_AND_SET_STR(xtvfsutl_verify_all_digitis(token), status, XTVFS_UTL_STAT_WRONG_REGION_OFFSET_FORMAT, offset_buffer, "");
			p_region->num_sectors = atoi(token);
		}

		/* region locator is the top level locator. Make sure there is no more to read. */
		token = strtok(0, ":");
		CHECK_AND_SET_STR(token == 0, status, XTVFS_UTL_STAT_WRONG_REGION_OFFSET_FORMAT, offset_buffer, 0);

	}
	
	status = XTVFS_UTL_STAT_OK;
	XDEBUG_EXIT_POINT

	return status;
}

/** @brief parse an Area Locator. Strips the string off the Area Locator part

	@param[in] locator_string - string representing the area locator (see definition above).
	At the end of the string, a ':' may be concatenated with some extra characters that are
	not part of the Area Locator
	
	@param[out] locator_string - string pointing to right after colon following the Area Locator.
	If the area locator ends the string, NULL is returned in this parameter.

	Example:
	If the string was originally "/dev/sda1:DEV:3:5" then the locator_string upon return will point
	to "3:5".

	@param[out] p_area - parsed locator

	@return
		XTVFS_UTL_STAT_OK on success
		XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FORMAT on failure

*/
static XTVFS_UTL_STAT xtvfsutl_read_area_locator(char **locator_string, DATS_AREA *p_area)
{
	XTVFS_UTL_STAT status = XTVFS_UTL_STAT_ERROR;
	char *token;
    XDEBUG_DEFINE_FUNC(xtvfsutl_read_area_locator);

	/* keep copy of the area for error print purposes. 
	Required since the parsing mutates the input string. */
	strncpy(s_area_locator_copy, *locator_string, MAX_AREA_LOCATOR_SIZE);
	s_area_locator_copy[MAX_AREA_LOCATOR_SIZE-1] = 0;

	/* read area type */
	token = xtvfsutl_strsep(locator_string, ':');
	p_area->area_type = xtvfsutl_area_type_str_to_id(token);
	CHECK_AND_SET_STR(p_area->area_type != XTVFS_DISK_REGION_UNDEF, status, XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FORMAT, s_area_locator_copy, "");
	
	/* handle case of PATH*/
	if (p_area->area_type == XTVFS_DISK_REGION_PATH)
	{
		CHECK_AND_SET_STR(*locator_string != 0, status, XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FORMAT, s_area_locator_copy, ""); /* for the case where the area locator is ended by 'PATH' (i.e. not followed by ':' and path name) */
		strncpy(p_area->path_name, xtvfsutl_strsep(locator_string, ':'), EMAXPATH);
		CHECK_AND_SET_STR(p_area->path_name[0] != 0, status, XTVFS_UTL_STAT_WRONG_AREA_LOCATOR_FORMAT, s_area_locator_copy, ""); /* for the case where the area locator is ended by 'PATH' (i.e. not followed by path name) */
		p_area->path_name[EMAXPATH-1] = 0;
		/* conver linux form '/' to xtvfs form '\' */
		xtvfsutl_strreplace(p_area->path_name, '/', '\\');
	}
	
	status = XTVFS_UTL_STAT_OK;
	XDEBUG_EXIT_POINT
		
	return status;
}


/** @brief parse a Device Locator. Strips the string off the Device Locator part

	@param[in] locator_string - string representing the Device Locator (see definition above).
	At the end of the string, a ':' may be concatenated with some extra characters that are
	not part of the Device Locator
	
	@param[out] locator_string - string pointing to right after the Device Locator

	Example:
	If the string was originally "/dev/sda1:DEV:3:5" then the locator_string upon return will point
	to "DEV:3:5".

	@param[out] p_area - parsed locator

	@return void
*/
static void xtvfsutl_read_device_locator(char **locator_string, char *dev_locator)
{
	strncpy(dev_locator, xtvfsutl_strsep(locator_string, ':'), MAX_DEVICE_NAME_BUFFER);
	dev_locator[MAX_DEVICE_NAME_BUFFER-1] = 0;
}



/** @brief converts area type string to area type id

	@param[in] type_name - string representing the area type (comming from the command line arguments)

	@return
		Valid AREA_TYPE if match found
		E_AREA_TYPE_NONE if match not found

*/
static XTVFS_DISK_REGION_TYPE xtvfsutl_area_type_str_to_id(char *type_name)
{
	int num_types = sizeof(s_area_types) / sizeof(AREA_TYPE_DESCRIPTION);
	int i;

	for (i=0;i<num_types;i++)
	{
		if(strcmp(s_area_types[i].type_name, type_name) == 0)
		{
			break;
		}
	}
	return (i<num_types) ? s_area_types[i].area_type_id : XTVFS_DISK_REGION_UNDEF;
}


/** @brief converts area type id to area type string

	@param[in] area - the area type and it path (for PATH type) 

	@param[out] name_result - string representing the area type. if it PATH - incluse the file name.
							if no match set in "unknown".

*/
static void xtvfsutl_area_type_id_to_str(DATS_AREA * area ,char *name_result)
{
	int num_types = sizeof(s_area_types) / sizeof(AREA_TYPE_DESCRIPTION);
	int i;

	for (i=0;i<num_types;i++)
	{
		if (s_area_types[i].area_type_id == area->area_type) {
			break ; 
		}
	}
	if (num_types == i) {
		strcpy(name_result,"unknown"); 
	} else if (XTVFS_DISK_REGION_PATH == area->area_type) {
		sprintf(name_result,"%s:%s", s_area_types[i].type_name, area->path_name); 
	} else {
		sprintf(name_result,"%s", s_area_types[i].type_name); 
	}
}

/** @brief converts power state string to it id

	@param[in] type_name - string representing the power state (comming from the command line arguments)

	@return
		Valid XTV_POWER_STATE if match found
		E_XTV_POWER_STATE_ERROR if match not found

*/
static XTV_POWER_STATE xtvfsutl_power_state_str_to_id(char *state_name)
{
	int num_states = sizeof(s_power_state_types) / sizeof(POWER_STATE_DESCRIPTION);
	int i;

	for (i=0; i<num_states ;i++)
	{
		if(strcmp(s_power_state_types[i].state_name, state_name) == 0)
		{
			break;
		}
	}
	return (i<num_states) ? s_power_state_types[i].power_state_id : E_XTV_POWER_STATE_ERROR;
}


/*****************************************************************************\
  Auxiliary Functions
\*****************************************************************************/

/****************************************************************************/

/*
	if xtvfs_utiles runs on PC (windows) and not STB
	we need to set emulation of a real disk
*/
static void xtvfsutl_prepare_system_to_address_correct_device(char * device_name)
{
#ifdef XTVSER_WINDOWS_ENVIRONMENT
	XTVFSSTATUS status ; 
	int span[1]; 
	char device_name_cpy[MAX_DEVICE_NAME_BUFFER]; 

	strcpy(device_name_cpy,device_name); 
	device_name_cpy[8]=0 ;
	/* 
          the number of physical drive:
	   if device name is /dev/hda  -span is 1 
	   if device name is /dev/hdB  -span is 2 and etc.. 
	*/
	span[0] = device_name_cpy[7]-'a' + 1 ; 
	XDEBUG_ASSERT((1 == span[0])||(2 == span[0])||(3 == span[0])||(4 == span[0])); 
	status = XTVFS_SetEmulationRealDisk(device_name_cpy,span,1,0); 
	XDEBUG_ASSERT(XTVFS_SUCCEED == status); 
#endif
}

/** @brief verify that a string is made of digits only 

	@param[in] str - string to test.

	@return
		1 if only digits
		0 if a non-digit appears in the string
*/
static int xtvfsutl_verify_all_digitis(char *str)
{
	int i = 0;
	while (str[i] != 0 && isdigit(str[i]))
	{
		i++;
	}
	return (str[i]==0); /* if we stopped on NULL terminator then the string had only digits. */
}


static int xtvfsutl_is_partition(char *device_name)
{
	return (isdigit(device_name[strlen(device_name)-1]));
}


/** @brief separates a string by a delimiter. Similar but not identical to the 
	functionality of strsep (part of non-ANSI C library)
	
	@param[in] p_str - pointer to a string to separate.
	@param[out] p_str - pointer to the string right after the delimiter, or NULL if delimiter not found.
	@param[in] delim - delimiter.

	@return original string
*/
static char * xtvfsutl_strsep(char **p_str, char delim)
{
	int i = 0;
	char *ret = *p_str;

	while ((*p_str)[i] != delim && (*p_str)[i] != 0)
	{
		i++;
	}
	if ((*p_str)[i] == 0)
	{
		*p_str = 0;
	}
	else
	{
		(*p_str)[i] = 0;
		*p_str += (i+1);
	}

	return ret;
}

/** @brief replace all appearance of 'from' char in a string with 'to' char. 
	
	@param[in /out] p_str - pointer to a string to do the replacement.
	@param[in] from - the char to be replaced.
	@param[in] to - the char to be set instead.

	@return original string
*/
static void xtvfsutl_strreplace(char *p_str, char from, char to)
{
	int i = 0;
	while (p_str[i] != 0)
	{
		if (p_str[i] == from){
			p_str[i] = to;
		}
		i++;
	}
}

static char * xtvfsutl_itoa_dec (unsigned long value, char *str) 
{
	sprintf(str,"%lu",value);
	return str;
}
/* 
	Used in make directory to remove the directory name to be created and leave the region indicator e.g. /dev/sda2, before doing path validation.
	The function looks for the point where the region name ends and then copy that portion to str
	dir_path[in, out]	- directory path, it is expected to be processed in the function
	str[out] - region name, assumed to be zeros on entry
*/
static void xtvfsutl_dir_name_extractor(char *str, char * dir_path)
{
	int k,j , i, len;
	char str1[EMAXPATH];
	if(dir_path[strlen(dir_path) - 1] == '\\'){
		dir_path[strlen(dir_path) - 1] = '\0';
	}
	strcpy(str1,dir_path);
	if(dir_path[0] != '\\'){
		sprintf(dir_path,"\\%s",str1);
	}
	len = strlen(dir_path) - 1;
	i = len;
	while(dir_path[i] != '\\')
	{
		if(i == 0)
			break;	/* backslash not found */
		i--;
	}
	/* backslash is expected, if not found then do nothing, leave str is zeroed as in at entry*/
	if (i != 0) {
		printf("i=%d, dir_path=%s, len=%d\n", i, dir_path, len);
		for(k =0,j = i;j < (len + 1);k++, j++)
			str[k] = dir_path[j];
		printf("i=%d, newstr=%s\n", i, str);
		/* extract the name of the directory to be added */
		strncpy(str,&dir_path[i],len+1-i);
		/* mark the end of existing path */
		dir_path[i] = '\0';	
	}
}

/*****************************************************************************\
  Help and Error Messages
\*****************************************************************************/

/** @brief  Print error messages based on status and two string arguments.
			The formatted output and semantics of all parameters is defined in 
			the global array "s_xtvfsutl_error_strings".
			Look there, it is pretty much straight forward what's going on. 
	
	@param[in] status - status based on which to print the error. 
	@param[in] str1 - first string in the formatted output.
	@param[in] str2 - second string in the formatted output.
*/
void xtvfsutl_print_error_message(XTVFS_UTL_STAT status, char *str1, char *str2)
{
	int i;
	int found = 0;
	int num_status = (sizeof(s_xtvfsutl_error_strings) / sizeof(XTVFSUTL_ERROR_STRINGS) );

    found = found; /* To Avoide warnings */
	for( i = 0 ; i < num_status ; i++)
	{
		if(s_xtvfsutl_error_strings[i].status == status)
		{
			fprintf(stderr, "XTVFSUTL error: ");
			fprintf(stderr, s_xtvfsutl_error_strings[i].formatted_string, str1, str2);
			found = 1;
			break;
		}
	}
	XDEBUG_ASSERT(found ==1);
}

/** @brief  Print help message for specific command.

	@param[in] p_command_info - command info containing all what's required for the print.
*/
void xtvfsutl_print_help_message(XTVFSUTL_COMMAND *p_command_info)
{
	printf(p_command_info->help_string);
}

/** @brief  Print error messages of dats

	@param[in] dats_status - the dats status to be print.
*/
void xtvfsutl_print_dats_error_message(DATS_STATUS dats_status)
{
	char error_string[MAX_DATS_ERROR_STRING];
	
	DATS_GetErrorString(dats_status, error_string);
	fprintf(stderr, "DATS error: %s.\n", error_string);
}
