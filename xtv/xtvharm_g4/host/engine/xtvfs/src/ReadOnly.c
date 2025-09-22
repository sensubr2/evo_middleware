#include "XtvFsApi.h"
#include "pcdisk.h"
#include "ReadOnly.h"

static int s_ok;

int ReadOnly(char* path)
{
	int ret;
	DROBJ *pobj = pc_fndnode(path);
	if(!pobj){
		s_ok = 0;
		return 0;
	}
	pobj->finode->fattribute |= ARDONLY;
	ret = pc_update_inode(pobj, 0, 0);
	pc_freeobj(pobj);
	return ret;
}

static int ReadOnlyEnum(char *path, xtvfsStatusObject *pstat)
{
	if(pstat->filename[0] == '.')
		return 0;
	s_ok = s_ok && ReadOnly(path);
	return 0;
}


int ReadOnlyAllDir(void)
{
	s_ok = 1;
	XTVFS_Enumerate(".",XTVFS_MATCH_DIR,"*", 1, ReadOnlyEnum);
	return s_ok;
}
