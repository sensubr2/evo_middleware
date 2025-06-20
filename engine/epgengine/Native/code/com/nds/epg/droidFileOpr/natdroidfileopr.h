/******************************************************************************
*           Copyright (c) 2014       : CISCO           						  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO.       					  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGE                                            	  *
*  Task/Module Name    :  Native part of file operatio                		  *
*  File Name           :  natdroidfileopr.h                           		  *
*  Author              :  Sunil H                                      		  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for file operations                		  *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#define DROID_MAX_FILE_NAME_LENGTH		(255)
#define DROID_MAX_MODE_LENGHT			(3)




#define NATFILE_natfopen		\
		Java_com_nds_core_epg_droidFileOpr_DroidFileOprImpl_natfopen
		
#define NATFILE_natfwrite		\
		Java_com_nds_core_epg_droidFileOpr_DroidFileOprImpl_natfwrite

#define NATFILE_natfread		\
		Java_com_nds_core_epg_droidFileOpr_DroidFileOprImpl_natfread
				
#define NATFILE_natfseek		\
		Java_com_nds_core_epg_droidFileOpr_DroidFileOprImpl_natfseek
						
#define NATFILE_natfclose		\
		Java_com_nds_core_epg_droidFileOpr_DroidFileOprImpl_natfclose

#define NATFILE_natremove		\
		Java_com_nds_core_epg_droidFileOpr_DroidFileOprImpl_natremove	


