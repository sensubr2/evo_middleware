/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  NatFFS.h
*  Author              :  KirtiK
*  Originated          :  05/05/06 15:22:44
*
*  Description         :  FFS module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   latishg  $$Date:   Jun 09 2006 11:24:44  $
*
******************************************************************************/

#ifndef _NAT_FFS_H_
#define _NAT_FFS_H_

#ifdef FEATURE_FFS

#define JNI_FILE_NOT_FOUND						(-31)		/* "File Not Found" */
#define JNI_FLASH_NO_SPACE						(-32)		/* "No Flash Memory" */
#define JNI_END_OF_FILE							(-33)		/* Attempt to write beyond end of file */
#define JNI_FILE_CORRUPT						(-34)		/* Corrupt file */
#define JNI_MANY_FILES_OPENED					(-35)
#define JNI_FILE_ALREADY_OPENED					(-36)

#define JNI_DIR_ALREADY_EXISTS                  (-40)
#define JNI_DIR_PATH_INVALID                    (-41)

#define JNI_INVALID_MODE						(-101)
#define JNI_INVALID_OFFSET						(-102)

#define		NATFFS_natGetFile										\
			Java_com_nds_core_epg_ffs_FFSManagerImpl_natGetFile

#define		NATFFS_natWrite											\
			Java_com_nds_core_epg_ffs_FFSFileImpl_natWrite

#define		NATFFS_natRead											\
			Java_com_nds_core_epg_ffs_FFSFileImpl_natRead

#define		NATFFS_natGetSize										\
			Java_com_nds_core_epg_ffs_FFSFileImpl_natGetSize

#define		NATFFS_natDelete										\
			Java_com_nds_core_epg_ffs_FFSFileImpl_natDelete

#define     NATFFS_natCreateDirectory \
            Java_com_nds_core_epg_ffs_FFSManagerImpl_natCreateDirectory

#define     NATFFS_natDeleteDirectory \
            Java_com_nds_core_epg_ffs_FFSManagerImpl_natDeleteDirectory

#define     NATFFS_natGetNumOfFiles \
            Java_com_nds_core_epg_ffs_FFSManagerImpl_natGetNumOfFiles

#define     NATFFS_natGetFileNames \
            Java_com_nds_core_epg_ffs_FFSManagerImpl_natGetFileNames

#endif /* FEATURE_FFS */

#endif /* _NAT_FFS_H_ */

