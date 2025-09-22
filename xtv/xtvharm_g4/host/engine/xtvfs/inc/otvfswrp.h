#ifndef _OTVFSMAP_H_
#define _OTVFSMAP_H_


#define TABLE_NAME      "A:\OTVERT.MAP"
#define BACKUP_TABLE_NAME   "A:\OTVERT2.MAP"

#define FS_NAME				"FS_PROTO"
#define DISK_NAME			"DISK_0"

#define AVAILABLE_NODE		0xffff

#define COMMIT()			WriteTableToDisk()
int InitialiseFsMap(int file_id);
int ert_fs_map_init(char* pathname);
int FnodeToName(ot_fnode fnode, char *path);


#endif

