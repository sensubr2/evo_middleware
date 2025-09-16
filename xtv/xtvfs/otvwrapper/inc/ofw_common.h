/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: Ofw_common.h $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 9/21/03 10:09a $    $Modtime: 9/21/03 10:08a $
  
\*****************************************************************************/


#ifndef _OFW_COMMON_H_
#define _OFW_COMMON_H_

/* the basic table unit */
typedef struct _tag_MMAC_NODE
{
	u_int64 dataFileSize;
	char    fileName[OTV_MAX_FILE_NAME_LENGTH + 1];
	char    dirName[OTV_MAX_FILE_NAME_LENGTH + 1];
	ot_fnode  parentNode; /* .. */
	ot_fnode  myNode;   /* . should be the same as the index that got here */
	unsigned long     fileType; /* if a file is it : dir/stream/non-stream */
	size_t    fileCount;  /* if dir then this is the number of file in it */
	ot_file_attr attrib;	/* store the otv attribute here for convenience */
	unsigned long     resv;   /* reserved flag for internal use */
}
MMAC_NODE;

void		OfwFileFreeAttr(ot_fnode file_node);
int			OfwFileChop(ot_fnode address, int offset, int seek);
int			OfwFileChopSave(ot_fnode address, int offset, int seek, ot_fnode new_node);
ssize_t		OfwDirectoryAllocEntry(ot_fnode dir_node);
ot_fnode	OfwFileAllocAttr(ot_fnode relative);
int			OfwFileWriteAttr(ot_fnode file_node,
				   ot_file_attr *attr);
int			OfwDirectoryWriteEntry(ot_fnode dir_node,
									 size_t entry_number,
									 charF name,
									 ot_fnode file_node);
ot_fnode	OfwDirectoryReadEntry(ot_fnode dir_node,
						size_t entry_number,
						charF name);


int OfwMyNode(ot_fnode node);
MMAC_NODE* OfwNodeGet(int i);



#endif /* _OFW_COMMON_H_ */
