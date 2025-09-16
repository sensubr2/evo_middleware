#ifndef __KERNEL__
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "XTVFSAPI.h"
#include "xtvdisk.h"
#include "dosinode.h"
#include "root_dir_cpy.h"
#include "xtvfs_xdebug.h"

XDEBUG_DEFINE_FILE("RootDirTestUtils.c",XFS)


/*
BuildRoot - creates entriesCount files in the root directory
Build2Sectors - creates files in the root directory sufficient to fill 2 root sectors with its inodes
BuildManyClusters - creates files in the root directory sufficient to fill clustersCount root clusters with its inodes
FastBuildManyClusters - fast fill clustersCount clusters of root directory with Inodes.
*/
 void BuildRoot(int entriesCount)
{
	int			i;
	char		filename[16];
	XTVFSSTATUS	stat;
	PCFD		pfd;

	for(i = 0; i < entriesCount; i++){
		sprintf(filename, "%d", i);
		stat = po_open(filename, PO_CREAT | PO_WRONLY, 0, -1, &pfd);
		assert(!stat);
		po_close(pfd);
	}
	po_flush_partition(GetPpartNumberFromFileHandle(pfd));
}	

 void Build2Sectors (int parameter)
{
	BuildRoot(1024 / sizeof(DOSINODE));
}


 void BuildManyClusters (int clustersCount)
{
	int			entries_in_cluster;


	if(!clustersCount)
		clustersCount = 1;

	entries_in_cluster = ROOT_CLUSTER_SIZE * 512 / sizeof(DOSINODE);
	BuildRoot((clustersCount * entries_in_cluster) - 2);
}



#endif /* __KERNEL__ */
