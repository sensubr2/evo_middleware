typedef struct dosinode {
        char    fname[8];
        char    fext[3];
        byte    fattribute;      /* File attributes */
        byte    resarea[4];
		word	fsize_high;	/* High part of file size */
		word	access_date;
        word    fclusterhi; /* This is where FAT32 stores file location */
        word  ftime;              /* time & date lastmodified */
        word  fdate;
        word  fcluster;        /* Cluster for data file */
        dword   fsize;            /* File size */
        } DOSINODE;

void pc_dos2inode (FINODE *pdir, DOSINODE *pbuff);
void pc_ino2dos (DOSINODE *pbuff, FINODE *pdir);
