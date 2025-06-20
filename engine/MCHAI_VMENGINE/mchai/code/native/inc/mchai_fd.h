/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/

#ifndef __mchai_fd_h__
#define __mchai_fd_h__

/*
 * All types, macros, and functions necessary to access FreezeDry'ed data
 */

/*
 * TODO: Identify which of these fields are only used when creating the
 * FD buffer, and move them to a different structure, so they don't take
 * up room at runtime.  Actutually, this structure is MUCH larger than
 * it needs to be.
 */
typedef struct {
	char * memBase;
	long 	memSize;
	long 	memUsedLo;
	short 	totDefsClass;
	short 	totDefsArray;
	short	totDefsRealClass;
	short 	totDefsIntrfcClass;
	short	arrBaseID;
	short	intfcBaseID;
	short 	totDefsFld;
	short 	totDefsMeth;
	short 	maxNumConst;
	short	maxMethsInClass;
	short 	initClsCnt;
	long	totSzConsts;
	long	totSzMeths;
	long 	totSzFiles;
	long 	totCodeLen;
	long 	totClsInitMethSz;

	long 	totRefsClass;
	long 	totRefsFld;
	long 	totRefsMeth;
	short 	totRefsIntrfc;

	short	totStatFldSz;		/* in longs */
	OBJ		mongoStatObj;
	
	short 	maxMethID;
	short	maxFldID;
	short	maxClsID;
	
	short	topClsID;
	short	objectClsID;
	short	stringClsID;
	
	short	strgCntFldID;
	short	strgValueFldID;
	short	strgOffsetFldID;
	
	short	mainMethID;
		/* We may need these to correctly call these methods */
	/*short	clsInitMethID; */
	/*short	finalizeMethID; */
	/*short	initVoidMethID; */
	
	short	defaultStkSize;				/* in longs */
	
	short	numStdErrorClasses;
	short	errorClassIDs[NUM_ERR_CLS];
	OFFSET	fldTabOffset;
	OFFSET	methTabOffset;
	OFFSET	intrfcTabOffset;
	OFFSET	constOffset;
	OFFSET	initOrdOffset;

	union {	
		FD_CLS_INFO_X_STRUCT *fcipX;
		OFFSET clsTabOffset;
	} fcipXX;						
	
	OFFSET arrTabOffset;

	short * inhTab;
	short * inhIdxTab;
	short * interfcFullTab;

} FD_LOAD_RESULTS;

#endif
