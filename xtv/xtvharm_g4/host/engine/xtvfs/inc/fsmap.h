/****************************************************************
*
* FILENAME 	: fsmap.h
*	
*
* PURPOSE 	: Exported function prototypes for file system wrapper
*	
*
* AUTHOR 	: PG
*
* DATE 
* $Date: 6/21/05 10:16a $
*
* $Revision: 1 $
*
*****************************************************************
*
* Copyright 2000 NEC Electronics (UK) Ltd. 
*
* This file is the property of NEC Electronics (UK) Ltd. The 
* unauthorised use, copy and transfer of all or any part of this
* file is forbidden.
*
*****************************************************************
*
* NEC Confidential - Subject to NDA
*
*****************************************************************
*
* $Log: /XTV/XTVHarmonizer/HarmG4/Target/INC/fsmap.h $
 * 
 * 1     6/21/05 10:16a Ysabban
 * Addition of the Harmonizer G4 to the VSS.
 * 
 * 1     6/30/04 2:49p Shrosenb
 * for platforms which will work with OpenTV
 * 
 * 2     12/06/00 4:33p Szak
 * XTVFS 64 after PERESTROYKA works on PC and NEC and compile on ST
 * 
 * 1     11/22/00 1:50p Szak
* Revision 1.1  2000/09/15 07:50:48Z  wood_k
* Initial revision
*  \main\3 6/13/00 2:36 PM grossmap
* After code review.  Header added, prototypes extern'ed
* 
****************************************************************/


#ifndef _FSMAP_H_
#define _FSMAP_H_

/****************************************************************/
/*                 EXPORTED FUNCTIONS                           */
/****************************************************************/
extern int InitialiseFsMap(int file_id);
extern int ert_fs_map_init(char* pathname);
extern int FnodeToName(ot_fnode fnode, char *path);

#endif
