#include <string.h>
#include <assert.h>
#include "xtvfs.h"
#include "pcdisk.h"
#include "extent.h"
#include "XtvPorting.h"
#include "XtvFsUtil.h"

#define ONE_WINDOW_SEMAPHORE
#ifdef PC_DEBUG
#define MAX_CLUSTER_SIZE	(4096) 
#else
#define MAX_CLUSTER_SIZE	(64 * 512) 
#endif

#define MAX_WRITE_OPENED	2
#define MAX_READ_OPENED		1
#define MAX_RW				(MAX_READ_OPENED + MAX_WRITE_OPENED)
#define MAX_OPENED			(2*MAX_RW + 1)
#define MAX_INDEX			(MAX_OPENED)
#define EXT					"_ext"

typedef struct extent{
	unsigned long lba_offset;	/* offset in file in sectors */
	unsigned long lba_start;	/* LBA of start of extent */
} EXTENT;

#define EXTENT_SIZE			sizeof(EXTENT)
#define	MAX_EXTENTS_COUNT	(MAX_CLUSTER_SIZE / EXTENT_SIZE)
#define	LAST_EXTENT_NUMBER	(MAX_EXTENTS_COUNT - 1)

typedef EXTENT				EXTENT_TABLE[MAX_EXTENTS_COUNT];
#define EXTENT_TABLE_SIZE	(sizeof(EXTENT_TABLE))
#define EXTENT_ERROR		(unsigned int) (-1)
typedef struct extent_window{
	void *			sem_handle;			/* window semaphor handle (used only if ONE_WINDOW_SEMAPHORE is not defined)  */
	EXTENT_TABLE	ExtentTable;	
	unsigned long	ExtentLast;			/* number of the last extent in the current table */
	unsigned long	FileSize;			/* stream file size in sectors */
	unsigned long	TablesCount;		/* 0 - means free */	
	unsigned long	TableNumber;		/* -1 means Table was not initialised */
	int				bLooping;			/* TRUE, if it is Instant replay file */
} EXTENT_WINDOW;


#define FILE_NAME_SIZE 80
typedef struct extent_file{
	EXTENT_WINDOW*	pExtentWindow;			/* 0 - means free */
	int				Handle;					/* stream file handle */
	int				LinkedNumber;			/* Number of linked file,0 means not linked */
	char			Name[FILE_NAME_SIZE];	/* stream file name */
	int				bWrite;					/* 1 for write file */ 
}EXTENT_FILE;

static struct {
	EXTENT_WINDOW*	pWindow;
	unsigned long	FileOffset;			/* offset in file in sectors */
	unsigned long	TableNumber;		/* -1 means Table was not initialised */
	int				ExtentNumber;		/* current cutting extent number */
//	EXTENT_FILE*	pWritingFile;
}CuttingEdge;

/* should not be directly used in the program */
static EXTENT_FILE		s_ExtentFilePoolMem[MAX_OPENED];		
static EXTENT_WINDOW	s_ExtentWindowPoolMem[MAX_OPENED];		
/* should be directly used in the program in place of "Mem" arrays */
static EXTENT_FILE*		s_ExtentFilePool	= &s_ExtentFilePoolMem[-1] ;		/* 0 don't use */
static EXTENT_WINDOW*	s_ExtentWindowPool	= &s_ExtentWindowPoolMem[-1];		/* 0 don't use */

static 	void *			s_FileSemaphore = 0;
static 	void *			s_WindowSemaphore = 0;

static 	XI64			sMinusClasterOffset;					/* -EXTENT_TABLE_SIZE */
static 	XI64			sMinus2ClasterOffset;					/* -2*EXTENT_TABLE_SIZE */
static 	XI64			sMinusExtentOffset;						/* -EXTENT_SIZE */
static 	XI64			sMinusLongOffset;						/* -LONG_SIZE */
static int				sbInitialized = 0;

/*SWaksman 4/3/2003 static variable and set API which defines whether to swap endians in 
ExtentTableRead & ExtentTableWrite. 
Implementation in extentw.c, prototype in transfer.h*/
static int				sSwapEndian	= 1;
void setSSwapEndianValue(int _sSwapEndian){sSwapEndian=_sSwapEndian;}
int  getSSwapEndianValue(){return sSwapEndian;}
/*SWaksman 4/3/2003*/

static void WindowLock(EXTENT_WINDOW*	pextentWindow)
{
#ifdef ONE_WINDOW_SEMAPHORE
	NDS_OS_RequestSemaphore(s_WindowSemaphore);
#else
	NDS_OS_RequestSemaphore(pextentWindow->sem_handle);
#endif
}

static void WindowUnlock(EXTENT_WINDOW*	pextentWindow)
{
#ifdef ONE_WINDOW_SEMAPHORE
	NDS_OS_ReleaseSemaphore(s_WindowSemaphore);
#else
	NDS_OS_ReleaseSemaphore(pextentWindow->sem_handle);
#endif
}


/* build extent file name, based on stream file name - replace file extention with "ext" */
void BuildExtFileName(char* fileName, char* extFileName)
{
	char *ext;
	strcpy(extFileName, fileName);
	ext = strrchr(extFileName, '.');
	if(ext)
		*ext = 0;
//	strcpy(extFileName, "\\");
	strcat(extFileName, ".ext");
}

#ifdef _MSC_VER
static int ExtentTableRead(PCFD fd,  byte *buf, word count)
{
	int readen;
    dword res;
	byte* endbuf;
	readen =  po_read(fd,  buf, count);
	if(sSwapEndian)
	{
		if(readen > 0){
			
			for (endbuf = buf + readen; buf < endbuf; buf += 4){
				res = buf[3];
				res |= buf[2] << 8;
				res |= buf[1] << 16;
				res |= buf[0] << 24;
				*((dword*) buf) = res;
			}
		}
	}
	return readen;
}

static int ExtentTableWrite(PCFD fd,  byte *buf, word count)
{
    dword res;
	byte* endbuf;
	byte* pbuf = buf;
	int written;
	
	if(sSwapEndian)
	{
		for (endbuf = buf + count; pbuf < endbuf; pbuf += 4)
		{
			res = *((dword*) pbuf) ;
			pbuf[3] = (byte)(res  & 0xff);
			pbuf[2] = (byte)((res >> 8) & 0xff);
			pbuf[1] = (byte)((res >> 16) & 0xff);
			pbuf[0] = (byte)((res >> 24) & 0xff);
		}
	}
	written =  po_write(fd,  buf, count);
	/*transform back */
	if(sSwapEndian)
	{
		for (; buf < endbuf; buf += 4)
		{
			res = buf[3];
			res |= buf[2] << 8;
			res |= buf[1] << 16;
			res |= buf[0] << 24;
			*((dword*) buf) = res;
		}
	}
	return written;
}

#else
#define ExtentTableWrite po_write
#define ExtentTableRead po_read
#endif


void ZeroWindow(EXTENT_WINDOW*	pextentWindow)
{
	memset(((char *)pextentWindow) + sizeof(pextentWindow->sem_handle), 0, sizeof(EXTENT_WINDOW) - sizeof(pextentWindow->sem_handle));
}
/* semaphore initialisation for extent files */
XTVFSSTATUS ExtSemInit()
{
	XTVFSSTATUS stat = 0;
	if(s_FileSemaphore)
		return stat;
	stat = (XTVFSSTATUS)NDS_OS_CreateSemaphore (&s_FileSemaphore, 1);
	if(NDS_OS_STATUS_OK != stat){
		XDBG_Printf("\n !!! ExtentInit:NDS_OS_CreateSemaphore(s_FileSemaphore) failed !!!\n");
		return stat;
	}
#ifdef ONE_WINDOW_SEMAPHORE
	stat = (XTVFSSTATUS)NDS_OS_CreateSemaphore (&s_WindowSemaphore, 1);
	if(NDS_OS_STATUS_OK != stat){
		XDBG_Printf("\n !!! ExtentInit:NDS_OS_CreateSemaphore(s_WindowSemaphore) failed !!!\n");
		return stat;
	}
#else
	{
		int i;
		for(i = 0; i < MAX_OPENED; i++){
			stat = NDS_OS_CreateSemaphore (&s_ExtentWindowPoolMem[i].sem_handle, 1);
			if(NDS_OS_STATUS_OK != stat){
				XDBG_Printf("\n !!! ExtentInit:NDS_OS_CreateSemaphore(s_ExtentWindowPoolMem[%d]) failed \n!!!", i);
				return stat;
			}
		}
	}
#endif
	return stat;
}

/* Extent subsystem initialization */
void ExtentInit()
{
	XI64 zero;

	if(sbInitialized)
		return;
	memset(s_ExtentFilePoolMem, 0, sizeof(s_ExtentFilePoolMem));
	memset(s_ExtentWindowPoolMem, 0, sizeof(s_ExtentWindowPoolMem));
	memset(&CuttingEdge, 0, sizeof(CuttingEdge));

	/* prepaire negative XI64 constants for seek */ 
	XI64SetLong(&zero, 0, 0);
	XI64SetLong(&sMinusClasterOffset, 0, EXTENT_TABLE_SIZE);
	XI64Sub(&sMinusClasterOffset, &zero, &sMinusClasterOffset);
	XI64Add(&sMinus2ClasterOffset, &sMinusClasterOffset, &sMinusClasterOffset);
	XI64SetLong(&sMinusLongOffset, 0, sizeof(long));
	XI64Sub(&sMinusLongOffset, &zero, &sMinusLongOffset);
	XI64SetLong(&sMinusExtentOffset, 0, EXTENT_SIZE);
	XI64Sub(&sMinusExtentOffset, &zero, &sMinusExtentOffset);
	sbInitialized = 1;
}

void ExtentFinish()
{
	sbInitialized = 0;
}

/* find free window in the window pool */
static int GetFreeWindow(void)
{
	int i;
//	NDS_OS_RequestSemaphore(s_WindowSemaphore);
	for(i = MAX_INDEX; i > 0; i--){
#ifndef ONE_WINDOW_SEMAPHORE
		WindowLock(&s_ExtentWindowPool[i]);
#endif
		if(!s_ExtentWindowPool[i].TablesCount)
			break;
#ifndef ONE_WINDOW_SEMAPHORE
		WindowUnlock(&s_ExtentWindowPool[i]);
#endif
	}
	if(i){					/* temporary mark as not free */
		s_ExtentWindowPool[i].TablesCount = (unsigned long)-1;
#ifndef ONE_WINDOW_SEMAPHORE
		WindowUnlock(&s_ExtentWindowPool[i]);
#endif
	}
//	NDS_OS_ReleaseSemaphore(s_WindowSemaphore);
	if(i <= MAX_RW)
		XDBG_Printf("\n !!! GetFreeWindow warning: %d, Windows:opened \n", MAX_INDEX - i); 
	return i;
}

/* find free file in file pool */
static int GetFreeFile(void)
{
	int i;
	NDS_OS_RequestSemaphore(s_FileSemaphore);
	for(i = MAX_INDEX; i > 0; i--){
		if(!s_ExtentFilePool[i].pExtentWindow)
			break;
	}
	if(i)					/* temporary mark as not free */
		s_ExtentFilePool[i].pExtentWindow = (EXTENT_WINDOW*)-1;
	NDS_OS_ReleaseSemaphore(s_FileSemaphore);
	if(i <= MAX_RW)
		XDBG_Printf("\n !!! GetFreeFile warning: %d, Windows:opened \n", MAX_INDEX - i); 
	return i;
}

/* find file, linked to current file for reuse of it's window */
static EXTENT_WINDOW* FindLinked(
			char*			fileName,		/* the current file name */
			int				table_number,	/* file table number of the current file */
			word			flag,			/* the current file open flag */
			EXTENT_FILE*	pextent_file,	/* the current file EXTENT_FILE */
			int*			plinked_file	/* out, file table number of the linked file */
								 )
{
	EXTENT_WINDOW*	pwindow = 0;	/* linked window */
	EXTENT_WINDOW*	pextent_window = 0;
	int				next_linked = 0;
	int				blooping = !!(flag & PO_LOOP);

	for(*plinked_file = MAX_INDEX; *plinked_file > 0; (*plinked_file)--){
		if(table_number == *plinked_file)
			continue;
		if(!strcmp(s_ExtentFilePool[*plinked_file].Name, fileName))
			break;
	}
	if(*plinked_file){ /* live pause or uppend during playback */
		/* link files */
		XDBG_Printf("\n  ExtentFileOpenStart:Use linked file\n");
		pextent_file->LinkedNumber = *plinked_file;
		next_linked = s_ExtentFilePool[*plinked_file].LinkedNumber;
		if(next_linked)
			s_ExtentFilePool[next_linked].LinkedNumber = table_number;
		else
			s_ExtentFilePool[*plinked_file].LinkedNumber = table_number;
		pwindow = s_ExtentFilePool[*plinked_file].pExtentWindow;
		if(blooping){
			pwindow->bLooping = blooping;
		if(next_linked)
			s_ExtentFilePool[next_linked].pExtentWindow->bLooping = blooping;
		}
		if((flag == PO_RDONLY) || (flag == PO_LOOP)){
			if(!pwindow->TableNumber)  /* writer is on first table - use his window */
				pextent_window = pwindow;
		} else if(pwindow->TableNumber == pwindow->TablesCount - 1)  /* reader is on the last table - use his window */
				pextent_window = pwindow;
		if(next_linked ){		/* make link triangle */
			if(!pextent_window){	/* try to use next linked window */
				pwindow = s_ExtentFilePool[next_linked].pExtentWindow;
				if(pwindow && (pwindow != (EXTENT_WINDOW*)EXTENT_ERROR)){
					if(blooping)
						pwindow->bLooping = blooping;
					if((flag == PO_RDONLY) || (flag == PO_LOOP)){
						if(!pwindow->TableNumber){  /* writer is on first table - use his window */
							pextent_window = pwindow;
							*plinked_file	= next_linked;
						}
					} else if(pwindow->TableNumber == pwindow->TablesCount - 1){  /* reader is on the last table - use his window */
							pextent_window = pwindow;
							*plinked_file	= next_linked;
					}
				}
			}
		}
	}
	return pextent_window;
}

/* common part of read and write extent files open 
1. Allocate EXTENT_FILE
2. Attach linked or allocate new Window
*/
static xtvfsFile ExtentFileOpenStart(
			char*	fileName,			/* in, stream file name */
			int		*ptable_number,		/* out, file table number */
			word	flag,				/* in, file open flag */
			int		*plinked_file		/* out, linked file number */
			)
{
	char			file_name[80] = "\\";
	word			mode;
	EXTENT_WINDOW*	pextent_window = 0;
	EXTENT_FILE*	pextent_file;
	xtvfsFile		handle;
	int i;
	
	*plinked_file =0;
	if(!sbInitialized){
		set_errno(XTVFS_E_INIT);
		XDBG_Printf("\n !!! ExtentFileOpenStart:Not initialised !!!\n");
		return WRONG_HANDLE;
	}
	/* Allocate EXTENT_FILE */
	*ptable_number = GetFreeFile();
	if(!*ptable_number){	/* no */
		set_errno(XTVFS_E_MFILE);
		XDBG_Printf("\n !!! ExtentFileOpenStart:No resurces: Files: %d, !!!\n",
			*ptable_number);
		return EXTENT_ERROR;
	}
	pextent_file = &s_ExtentFilePool[*ptable_number];
	BuildExtFileName(fileName, file_name);
	mode = PS_IREAD;
	if(flag != PO_RDONLY)
		mode |= PS_IWRITE;
	handle = po_open(file_name, flag, mode);
	if(handle == -1)
	{
		memset(pextent_file, 0, sizeof(EXTENT_FILE));
		XDBG_Printf("\n ExtentFileOpenStart( %s ): failed to open extent file\n", fileName);
		return WRONG_HANDLE;
	}
	pextent_file->Handle = handle;
		/* prepair extent table */
	strncpy(pextent_file->Name, fileName, FILE_NAME_SIZE);
		/* Attach linked or allocate new Window */
	/* check for live pause */
	pextent_window = FindLinked(fileName, *ptable_number, flag, pextent_file, plinked_file);
	if(!pextent_window){			/* should have own window */
		NDS_OS_RequestSemaphore(s_WindowSemaphore);
		i = GetFreeWindow();
		NDS_OS_ReleaseSemaphore(s_WindowSemaphore);
		if(!i){	/* no */
			set_errno(XTVFS_E_MFILE);
			XDBG_Printf("\n !!! ExtentReadFileOpen:No resurces:  Windows: %d !!!\n", i);
			return EXTENT_ERROR;
		}
		XDBG_Printf("\n  ExtentFileOpenStart:Open new window\n");
		pextent_window = &s_ExtentWindowPool[i];
		XDBG_Printf("  ExtentReadFileOpen:%s: File: %d, Window: %d \n", fileName, *ptable_number, i); 
		if(*plinked_file)
			pextent_window->bLooping = s_ExtentFilePool[*plinked_file].pExtentWindow->bLooping;
		else if(flag & PO_LOOP)
			pextent_window->bLooping = 1;
		pextent_window->TableNumber = EXTENT_ERROR;
	}
	pextent_file->pExtentWindow = pextent_window;
	return handle;
}

/* open new window, when you need to move from shared */
static EXTENT_WINDOW* OpenNewWindow(EXTENT_FILE* pextent_file)
{		/* read uses the same window - open new */
	EXTENT_WINDOW* pextent_window;
	EXTENT_WINDOW* pwindow = pextent_file->pExtentWindow;
	int i = GetFreeWindow();
	if(!i){	/* no */
		set_errno(XTVFS_E_MFILE);
		XDBG_Printf("\n !!! OpenNewWindow:No resurces: Windows: %d \n!!!", i);
		WindowUnlock(pwindow);
		return 0;
	}
	pextent_window				= &s_ExtentWindowPool[i];
	NDS_OS_RequestSemaphore(pextent_window->sem_handle);
	pextent_window->FileSize	= pwindow->FileSize;	
	pextent_window->TablesCount	= pwindow->TablesCount;
	pextent_window->bLooping	= pwindow->bLooping;
	pextent_window->TableNumber = EXTENT_ERROR;
	pextent_file->pExtentWindow	= pextent_window;
	NDS_OS_ReleaseSemaphore(pwindow->sem_handle);
	return pextent_window;
}

/* open extent file for recording */
unsigned int ExtentWriteFileOpen(
					char*					fileName, 
					enum WriteFileOpenFlag	b_append		/* 0 for new or truncate, 1 for append */
					)
{
	xtvfsFile		handle;
	int				i, j, table_number, linked_file = 0;
	xtvfsMode		mode = 0;
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	word				flag = 0;

	mode = PS_IWRITE+PS_IREAD;
	flag = PO_RDWR;
	if(b_append == WFOF_Looping)
		flag = PO_LOOP;
	else if(b_append != WFOF_Append)
		flag += PO_CREAT+PO_TRUNC;

	handle = ExtentFileOpenStart(fileName, &table_number, flag, &linked_file);
	if(WRONG_HANDLE == handle)
		return handle;
	pextent_file = &s_ExtentFilePool[table_number];
	strncpy(pextent_file->Name, fileName, FILE_NAME_SIZE);
	handle = pextent_file->Handle;
	pextent_window = pextent_file->pExtentWindow;

	i = 0;
	WindowLock(pextent_window);
	if(b_append == WFOF_Append){	/* read in */
		if(linked_file){			/* try to reuse the linked window, if it is the last */
			if(pextent_window->TableNumber != pextent_window->TablesCount - 1){ /* it is not last - read in */
				XI64 offset, offset1; 
				XI64SetLong(&offset, 0, (pextent_window->TablesCount - 1) * EXTENT_TABLE_SIZE);
				if( !po_lseek(handle, &offset, PSEEK_SET, &offset1)
					|| (0xffff == ExtentTableRead(handle, (byte *)&pextent_window->ExtentTable, EXTENT_TABLE_SIZE))
				  ){
					po_close(handle);
					WindowUnlock(pextent_window);
					return EXTENT_ERROR;
				}
			}
		} else{	/* doesn't have linked window - read in */
			pextent_window->TablesCount = 1; /* to avoid 0, free window indicator */
			do{				/* end of offset table will be determined by offset decreseng */
				j = i;
				i = ExtentTableRead(handle, (byte *)&pextent_window->ExtentTable, EXTENT_TABLE_SIZE);
				if(0xffff == i){	/* read failed */
					po_close(handle);
					WindowUnlock(pextent_window);
					return EXTENT_ERROR;
				}
				pextent_window->TablesCount++;
			}while(i == EXTENT_TABLE_SIZE);
			pextent_window->TablesCount--;		/* >0 */
			if(i){	/* the last read was not empty */
				XI64 minus_offset, zero;
				XI64SetLong(&zero, 0, 0);
				XI64SetLong(&minus_offset, 0, i);
				XI64Sub(&minus_offset, &zero, &minus_offset);
				po_lseek(handle, &minus_offset, XFS_SEEK_MODE_CUR, 0);
				pextent_window->ExtentLast = (i - 1) / EXTENT_SIZE;
			} else{ /* the last read was empty - try previous */
				if(pextent_window->TablesCount == 1){	/* table is empty */
					pextent_window->ExtentLast = 0;
				} else { 
					pextent_window->TablesCount--;
					pextent_window->ExtentLast = MAX_EXTENTS_COUNT - 1;
					po_lseek(handle, &sMinusClasterOffset, XFS_SEEK_MODE_CUR, 0);
				}
			}
		}
		pextent_window->FileSize = pextent_window->ExtentTable[pextent_window->ExtentLast].lba_offset;
	}else{
		pextent_window->TablesCount = 1;
	}
	pextent_window->TableNumber = pextent_window->TablesCount - 1;
	WindowUnlock(pextent_window);
	pextent_file->bWrite = 1;
//	assert(pextent_window->ExtentTable[pextent_window->ExtentLast.lba_offset] == 0);
	return table_number;
}

static int SameWindow(EXTENT_FILE*	pextentFile)
{
	EXTENT_FILE* plinked_file;
	if(pextentFile->LinkedNumber == 0)
		return 0;
	plinked_file = &s_ExtentFilePool[pextentFile->LinkedNumber];
	if(pextentFile->pExtentWindow == plinked_file->pExtentWindow)
		return 1;
	plinked_file = &s_ExtentFilePool[plinked_file->LinkedNumber];
	if(plinked_file == pextentFile)
		return 0;
	if(pextentFile->pExtentWindow == plinked_file->pExtentWindow)
		return 1;
	return 0;
}

/* Add extent in process of writing 
	add extent to table. If it adjacent to current extent, increase it, othervise increase table 
	Only appenf is done (asserted, that extent is added to end of file, so parameter lbaOffset is not used 
*/
void ExtentAdd(
		unsigned int	table_number,		/* returned by ExtentWriteFileOpen */
		unsigned long	lbaOffset,			/* offset in file in sectors, is not used */
		unsigned long	lbaStart,			/* LBA on disk */
		unsigned long	size				/* block size */
		)
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	unsigned long	next_offset;

	if(!sbInitialized){
		set_errno(XTVFS_E_INIT);
		XDBG_Printf("\n !!! ExtentAdd:Not initialised !!!\n");
		return;
	}
	assert(table_number <= MAX_OPENED);

	pextent_file	= &s_ExtentFilePool[table_number];
	pextent_window	= pextent_file->pExtentWindow;

	WindowLock(pextent_window);
	next_offset = pextent_window->ExtentTable[pextent_window->ExtentLast].lba_offset + size;
	if(lbaStart != pextent_window->ExtentTable[pextent_window->ExtentLast].lba_start){ /* new extent should be added */
		pextent_window->ExtentTable[pextent_window->ExtentLast].lba_start = lbaStart;
		if(pextent_window->ExtentLast >= LAST_EXTENT_NUMBER){ /* table is full - write it to file */
			ExtentTableWrite(pextent_file->Handle, (byte *)&pextent_window->ExtentTable, EXTENT_TABLE_SIZE);

			if(SameWindow(pextent_file)){	/* window is used by linked file - open new */
				pextent_window = OpenNewWindow(pextent_file);
				if(!pextent_window)
					return;
			}
			pextent_window->ExtentLast = 0;
			pextent_window->TableNumber = pextent_window->TablesCount;
			pextent_window->TablesCount++;
		} else{
			pextent_window->ExtentLast++;
		}
	}
	/* fill in extent */
	pextent_window->ExtentTable[pextent_window->ExtentLast].lba_start = lbaStart + size;
	pextent_window->ExtentTable[pextent_window->ExtentLast].lba_offset = next_offset;
	pextent_window->FileSize = pextent_window->ExtentTable[pextent_window->ExtentLast].lba_offset;
	/* update linked files size */
	if(pextent_file->LinkedNumber){ 
		EXTENT_FILE*	plinked_file = &s_ExtentFilePool[pextent_file->LinkedNumber];
		EXTENT_WINDOW*	plinked_window = plinked_file->pExtentWindow;
		if(plinked_window)
			plinked_window->FileSize = pextent_window->FileSize;
		if(plinked_file->LinkedNumber && (plinked_file->LinkedNumber != (int)table_number)){ /* update second linked file size */
			plinked_file = &s_ExtentFilePool[plinked_file->LinkedNumber];
			plinked_window = plinked_file->pExtentWindow;
			if(plinked_window)
				plinked_window->FileSize = pextent_window->FileSize;
		}

	}
#ifdef DEBUG
	XDBG_Printf("\n  ExtentAdd:pextent_window->ExtentLast = %d, lba = %d\n", pextent_window->ExtentLast, lbaStart + size);
#endif
	WindowUnlock(pextent_window);
}

/* Set file size in process of writing */
unsigned long ExtentSetSize(								
		unsigned int	extentHandle,		/* returned by ExtentWriteFileOpen */
		unsigned long	size				/* File size (in sectors  */
		)
{
	int delta;
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;

	pextent_file	= &s_ExtentFilePool[extentHandle];
	pextent_window	= pextent_file->pExtentWindow;
	WindowLock(pextent_window);
	/* we suppose, that change could be only in the last extent */
	delta = pextent_window->ExtentTable[pextent_window->ExtentLast].lba_offset - size;
	if(delta < 0){
		XDBG_Printf("\n  ExtentSetSize:delta = %d < 0\n", delta);
		WindowUnlock(pextent_window);
		return EXTENT_ERROR;
	} else {
		pextent_window->ExtentTable[pextent_window->ExtentLast].lba_offset = size;
		pextent_window->ExtentTable[pextent_window->ExtentLast].lba_start -= delta;
		if(pextent_window->bLooping)
			size -= CuttingEdge.FileOffset;
	}
	WindowUnlock(pextent_window);
	return size;
}

/* common part of read/write file close */
static void CloseFile(EXTENT_FILE*	pextentFile)
{
	EXTENT_WINDOW*	pextent_window = pextentFile->pExtentWindow;

	if(!pextent_window)
		return;

	if(!SameWindow(pextentFile)){		/* nobody uses the window - clean it*/
		WindowLock(pextent_window);
		ZeroWindow(pextent_window);
		WindowUnlock(pextent_window);
	}
	if(pextentFile->LinkedNumber){		/* update links in linked files */
		EXTENT_FILE* plinked_file = &s_ExtentFilePool[pextentFile->LinkedNumber];
		EXTENT_FILE* plinked_file2 = &s_ExtentFilePool[plinked_file->LinkedNumber];
		if(plinked_file2 == pextentFile)
			plinked_file->LinkedNumber = 0;
		else{
			plinked_file2->LinkedNumber = pextentFile->LinkedNumber;
		}
	}
	memset(pextentFile, 0, sizeof(EXTENT_FILE));
}

/* close recording file */
void ExtentWriteFileClose(unsigned int table_number)
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	
	if(!sbInitialized){
		set_errno(XTVFS_E_INIT);
		XDBG_Printf("\n !!! ExtentWriteFileClose:Not initialised !!!\n");
	}
/*	XDBG_Printf("\n ExtentWriteFileClose( %u )", table_number);*/

	pextent_file	= &s_ExtentFilePool[table_number];
	pextent_window	= pextent_file->pExtentWindow;
	XDBG_Printf("\n SZ@NDS ExtentWriteFileCloseStart: table %d Size = %d\n",table_number, (pextent_window->ExtentLast + 1) * EXTENT_SIZE);

	WindowLock(pextent_window);

	ExtentTableWrite(pextent_file->Handle, (byte *)&pextent_window->ExtentTable, 
		(word)((pextent_window->ExtentLast + 1) * EXTENT_SIZE));
	po_close(pextent_file->Handle);
	XDBG_Printf(" SZ@NDS ExtentWriteFileClose: table %d Size = %d\n",table_number, (pextent_window->ExtentLast + 1) * EXTENT_SIZE);
	XDBG_Printf("  ExtentWriteFileClose:pextent_window->ExtentLast = %d\n", pextent_window->ExtentLast);
	WindowUnlock(pextent_window);
	CloseFile(pextent_file);
}


/* open playback file */
unsigned int ExtentReadFileOpen(char* fileName)
{
	xtvfsFile		handle;
	int				i = 0, table_number, linked_file = 0;
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	unsigned int	ret = EXTENT_ERROR;

/*	XDBG_Printf("\n ExtentReadFileOpen( %s )", fileName); */
	ret = ExtentFileOpenStart(fileName, &table_number, PO_RDONLY, &linked_file);
	if(WRONG_HANDLE == ret)
		return ret;
	pextent_file = &s_ExtentFilePool[table_number];
	handle = pextent_file->Handle;
	pextent_window = pextent_file->pExtentWindow;
	WindowLock(pextent_window);
	if(pextent_window->TablesCount == -1){	/* new table on new file */
		int j = 0;
		pextent_window->TablesCount = 1; /* to avoid 0 - free window indicator, later we decrese it. */
		do{	/* read table from the file till the end */
			j = i;
			pextent_window->TablesCount++;
			i = ExtentTableRead(handle, (byte *)pextent_window->ExtentTable, EXTENT_TABLE_SIZE);
		}while(i);
		if(pextent_window->TablesCount < 3){
			XDBG_Printf("\n SZ@NDS ExtentReadFileOpen: Failed to read extent File %s !!!\n", fileName);
			ret = EXTENT_ERROR;
		}else{
			pextent_window->TablesCount -= 2;	/* >0 */
			pextent_window->TableNumber = pextent_window->TablesCount - 1;
			i = (j / EXTENT_SIZE) - 1;
			pextent_window->FileSize = pextent_window->ExtentTable[i].lba_offset;
			pextent_window->ExtentLast	= i;
			if(!pextent_window->FileSize){
				XDBG_Printf("\n SZ@NDS ExtentReadFileOpen: File %s Size = 0!!!\n, fileName");
				ret = EXTENT_ERROR;
			} 
		}
	}
#if 0
	else if(pextent_window->TableNumber == -1){ /* Table was not initialised */
		po_lseek(handle, 0, XFS_SEEK_MODE_SET, 0);
		i = ExtentTableRead(handle, (byte *)pextent_window->ExtentTable, EXTENT_TABLE_SIZE);
		pextent_window->ExtentLast	= (i / EXTENT_SIZE) - 1;
	}
#endif //0
	if(ret == EXTENT_ERROR){
		ZeroWindow(pextent_window);
		memset(pextent_file, 0, sizeof(EXTENT_FILE));
		if(handle != -1)
			po_close(handle);
	}
//	pextent_window->TableNumber = 0;
	WindowUnlock(pextent_window);
	return table_number;
}

/* calculate contigues block by file offset and extent  */
static unsigned long CalculateExtent(EXTENT_WINDOW*	pextent_window, unsigned long lbaOffset, 
									 unsigned long next_lba_offset, int i, unsigned long* psize)
{
	unsigned long	size, lbaStart;

	lbaStart = pextent_window->ExtentTable[i].lba_start + lbaOffset -pextent_window->ExtentTable[i].lba_offset;
	size = next_lba_offset - lbaOffset;
	if((*psize >= size) )
		if(next_lba_offset == pextent_window->FileSize)
	{
		XDBG_Printf(" SZ@NDS Interpolate: EOF warning\n"); 
		set_errno(XTVFS_E_EOF);
	}
	*psize = size;
	return lbaStart;
}


/*	
	Find LBA and size of contiguous block corresponding to given file ofset
	provided table index with lba_offset > given lbaOffset
*/
static unsigned long Interpolate(
						EXTENT_FILE*	pextent_file,
						unsigned long	lbaOffset,			/* offset in file in sectors */
						unsigned long*	psize,				/* out: size of contiguous block */
						int				upperBound			/* number of extent with lba_offset > lbaOffset */
						)
{
	unsigned long	lbaStart = 0;
	XI64			newOffset;
	int				nread, i;
	unsigned long	next_lba_offset;		/* extent with lba_offset > lbaOffset, we look for minimal */ 
	xtvfsFile		handle = pextent_file->Handle;
	EXTENT_WINDOW*	pextent_window = pextent_file->pExtentWindow;
//	unsigned long	size;

//	*psize = 0;

	next_lba_offset = pextent_window->ExtentTable[upperBound].lba_offset;

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS Interpolate: lbaOffset = %u, upperBound = %d, next_lba_offset = %u \n",
		lbaOffset, upperBound, next_lba_offset);
#endif
	if(upperBound == 0){ //try previous table
		if(SameWindow(pextent_file)){
			unsigned long	table_number = pextent_window->TableNumber;
			pextent_window = OpenNewWindow(pextent_file);
			pextent_window->TableNumber = table_number;

			if(!pextent_window)
				return 0;
		}
		pextent_window->ExtentLast = LAST_EXTENT_NUMBER;
		upperBound						= LAST_EXTENT_NUMBER;
		XDBG_Printf(" SZ@NDS Interpolate: try previouds table\n");
		while(pextent_window->TableNumber > 0){
			XI64 offset;
			pextent_window->TableNumber--;
			XI64SetLong(&offset, 0, pextent_window->TableNumber * EXTENT_TABLE_SIZE);
			po_lseek(handle, &offset , XFS_SEEK_MODE_SET, &newOffset);
			nread = ExtentTableRead(handle, (byte *)pextent_window->ExtentTable, EXTENT_TABLE_SIZE);
			assert(nread == EXTENT_TABLE_SIZE);
			pextent_window->ExtentLast = (nread / EXTENT_SIZE) - 1;
			if(pextent_window->ExtentTable[0].lba_offset <= lbaOffset)
				break;
			next_lba_offset = pextent_window->ExtentTable[0].lba_offset;
		}
	}
	for(i = upperBound; i >= 0; i--){
		if(lbaOffset >= pextent_window->ExtentTable[i].lba_offset){
			lbaStart = CalculateExtent(pextent_window, lbaOffset, next_lba_offset, i, psize);
			break;
		}
		next_lba_offset = pextent_window->ExtentTable[i].lba_offset;
	}
#ifdef DEBUG
	XDBG_Printf(" %d) = 0x%x", *psize, lbaStart);
#endif
	WindowUnlock(pextent_window);
	return lbaStart;
}

int GetSizeFromExtentFile(char* name,XI64* size)
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	unsigned int  table_number= ExtentReadFileOpen(name);
	if(!table_number){
		XDBG_Printf(" \n GetSizeFromExtentFile: ExtentReadFileOpen (%s) failed", name);
		return 0;
	}
	pextent_file = &s_ExtentFilePool[table_number];
	pextent_window = pextent_file->pExtentWindow;
	XI64SetLong(size, 0, pextent_window->FileSize);
	XI64ShiftL(size, size, 9);
	ExtentReadFileClose(table_number);
	return 1;
}


unsigned long ExtentGet(
						unsigned int	table_number,		/* returned by ExtentWriteFileOpen */
						unsigned long	lbaOffset,			/* offset in file in sectors */
						unsigned long*	psize				/* out: size of contiguous block */
						)

{
	int				 rest, nread = 0;
	xtvfsFile		handle;
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	unsigned int	i = 0;

	if(!sbInitialized){
		set_errno(XTVFS_E_INIT);
		XDBG_Printf("\n !!! ExtentGet:Not initialised !!!\n");
		return WRONG_HANDLE;
	}
#ifdef DEBUG
	XDBG_Printf(" ExtentGet( %u, 0x%x, 0x%x )\n", table_number, lbaOffset, *psize);
#endif
	assert((table_number > 0) && (table_number <= MAX_OPENED));

	pextent_file	= &s_ExtentFilePool[table_number];
	pextent_window	= pextent_file->pExtentWindow;
	assert(pextent_window);

	if(pextent_window->bLooping && (lbaOffset < CuttingEdge.FileOffset)){
		set_errno(XTVFS_E_BOF);
		return 0;
	}
	handle = pextent_file->Handle;
	WindowLock(pextent_window);

	do{
		for(; i <= pextent_window->ExtentLast ; i++){
			if(lbaOffset < pextent_window->ExtentTable[i].lba_offset){
				return Interpolate(pextent_file, lbaOffset, psize, i);
			}
		}
		if(!lbaOffset){
			XDBG_Printf("\nSZ@NDS ExtentGet: EOF on lbaOffset = %d !!!\n", lbaOffset);
		}
		/* lbaOffset more than in current window */
		/* are we in write window? */ 
		if(SameWindow(pextent_file))
			break;					/* Yes - nothing more to look for */
		/* no - let's check, if we linked */
		if(pextent_file->LinkedNumber){	/* yes, lets check write window */
			EXTENT_FILE*	plinked_file = &s_ExtentFilePool[pextent_file->LinkedNumber];
			EXTENT_WINDOW*	plinked_window = plinked_file->pExtentWindow;
			if(lbaOffset >= plinked_window->ExtentTable[0].lba_offset){		/* write window is OK for us, lets use it */
				int bsame_window = SameWindow(pextent_file);
				pextent_file->pExtentWindow = plinked_window;
				WindowUnlock(pextent_window);
				if(!bsame_window)
					ZeroWindow(pextent_window);
				pextent_window = plinked_window;
				WindowLock(pextent_window);
				nread = 1;	/* to make loop to continue */ 
				i = 0;
				continue;
			} else if(plinked_window->TablesCount - pextent_window->TableNumber == 2){  /* write table number = tables count - 1 */ 
				unsigned long lbaStart = CalculateExtent(pextent_window, lbaOffset, 
						plinked_window->ExtentTable[0].lba_offset, pextent_window->ExtentLast, psize);
				WindowUnlock(pextent_window);
				return lbaStart;
			}
		}
		/* try to read more */
		rest = LAST_EXTENT_NUMBER - pextent_window->ExtentLast;
		if( rest > 0){		/* table not full - try to fill it */
			nread = ExtentTableRead(handle, (byte *)&pextent_window->ExtentTable[i], (word)(rest * EXTENT_SIZE));
			pextent_window->ExtentLast += nread / EXTENT_SIZE;
		} else if(rest == 0){			/* try the next claster */
			nread = ExtentTableRead(handle, (byte *)pextent_window->ExtentTable, EXTENT_TABLE_SIZE);
			if(nread){
				pextent_window->ExtentLast = (nread / EXTENT_SIZE) - 1;
				pextent_window->TablesCount++;
				i = 0;
			}
#ifdef DEBUG
		XDBG_Printf(" ExtentGet: nread %d rest %d\n", nread, rest);
#endif
		} else {
			XDBG_Printf("\n !!! ExtentGet: rest = %d < 0 !!!\n", nread, rest);
			WindowUnlock(pextent_window);
			return 0;
		}
	}while(nread);
	WindowUnlock(pextent_window);
	XDBG_Printf(" ExtentGet: EOF\n");
	set_errno(XTVFS_E_EOF);
	*psize = 0;
	return 0;	/* out of the file */
}

/* close playback file */
void ExtentReadFileClose(unsigned int table_number)
{	
	EXTENT_FILE*	pextent_file;
	if(!sbInitialized){
		set_errno(XTVFS_E_INIT);
		XDBG_Printf("\n !!! ExtentReadFileClose:Not initialised !!!\n");
		return ;
	}
/*	XDBG_Printf("\n ExtentReadFileClose( %u )", table_number); */
	assert(table_number <= MAX_OPENED);
	pextent_file	= &s_ExtentFilePool[table_number];
	po_close(pextent_file->Handle);
	CloseFile(pextent_file);
}

/* write extent handle to stream file PC_FILE */
void   SetExtHandle(xtvfsFile fileHandle, unsigned int extHandle)
{
	PC_FILE *		pfile;

	if(!sbInitialized){
		XDBG_Printf("\n !!! SetExtHandle:Not initialised !!!\n");
		set_errno(XTVFS_E_INIT);
		return ;
	}

/*	XDBG_Printf("\n SetExtHandle( %u, %x)", fileHandle, extHandle);*/
	pfile = pc_fd2file(fileHandle, 0);
	pfile->ext_handle = extHandle;
//	pfile->pobj->finode->fattribute |= AVFS;
}

/* get extent handle (table number ) from stream file PC_FILE */
unsigned int	GetExtHandle(xtvfsFile fileHandle)
{
	PC_FILE *		pfile;

	if(!sbInitialized){
		set_errno(XTVFS_E_INIT);
		XDBG_Printf("\n !!! GetExtHandle:Not initialised !!!\n");
		return WRONG_HANDLE;
	}
	pfile = pc_fd2file(fileHandle, 0);
#ifdef FULL_DEBUG
	XDBG_Printf("\n GetExtHandle( %u ) = 0x%x\n", fileHandle, pfile->ext_handle); 
#endif
	return pfile->ext_handle;
}

/* get file handle of extent file from stream file PC_FILE */
unsigned int	GetExtFileHandle(xtvfsFile fileHandle)
{
	unsigned int n = GetExtHandle(fileHandle);
	EXTENT_FILE*	pextent_file = &s_ExtentFilePool[n];
	return pextent_file->Handle;
}

/* check if the file is stream and if yes - close extent file */
void ExtClose(xtvfsFile fileHandle)
{
	PC_FILE *		pfile;
	unsigned char	atrib;

	if(!sbInitialized){
		set_errno(XTVFS_E_INIT);
		XDBG_Printf("\n !!! ExtClose:Not initialised !!!\n");
		return;
	}
/*	XDBG_Printf("\n ExtClose( %u )", fileHandle); */
	pfile = pc_fd2file(fileHandle, 0);
	if(!pfile)
		return;
	atrib = pfile->pobj->finode->fattribute;
	if(atrib & AVFS){
		unsigned int table_number = pfile->ext_handle;
		EXTENT_FILE*	pextent_file;
		pextent_file	= &s_ExtentFilePool[table_number];
		if(pextent_file->bWrite)
			ExtentWriteFileClose(table_number);
		else
			ExtentReadFileClose(table_number);
		pfile->ext_handle = 0;
	}
}

/* check if the file is stream and if yes - delete extent file */
void ExtentFileDelete(char* fileName)
{
	unsigned char	attrib = 0;
	char			file_name[80] = "\\";

	if (!pc_get_attributes(fileName,&attrib)){
		XDBG_Printf("SZ@NDS ExtentFileDelete faild %s\n",fileName); 
		return;
	}
	if(!(attrib & AVFS))
		return;
	BuildExtFileName(fileName, file_name);
	pc_unlink(file_name);
}

/* cut from the beginning of stream file size bytes */
unsigned long ExtentCutHead(unsigned int table_number, unsigned long size)
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	unsigned long	new_start_lba;
	unsigned short	stat;
#ifdef DEBUG
	XDBG_Printf(" ExtentCutHead( %u, %u )\n", table_number, size);
#endif
	assert((table_number > 0) && (table_number <= MAX_OPENED));

	pextent_file	= &s_ExtentFilePool[table_number];
	assert(pextent_window == CuttingEdge.pWindow);
	CuttingEdge.FileOffset += size;
	new_start_lba = ExtentGet(table_number, CuttingEdge.FileOffset, &size);
	pextent_window	= pextent_file->pExtentWindow;
	if(pextent_window->TableNumber == 0)
		return new_start_lba;
	/* more than one table in the extent file. 
		if Cutting Ege offset is more then the first table - cut it */ 
	NDS_OS_RequestSemaphore(s_WindowSemaphore);
	stat = CutDataHead(pextent_file->Handle, EXTENT_TABLE_SIZE);
	assert(!stat);
	pextent_window->TableNumber--;
	pextent_window->FileSize -= EXTENT_TABLE_SIZE;
	pextent_window->TablesCount--;
	if(pextent_file->LinkedNumber){
		EXTENT_FILE* pfile;
		pfile = &s_ExtentFilePool[pextent_file->LinkedNumber];
		if(pfile->pExtentWindow != pextent_window){
			pfile->pExtentWindow->TableNumber--;
			pfile->pExtentWindow->FileSize -= EXTENT_TABLE_SIZE;
			pfile->pExtentWindow->TablesCount--;
		}
		if((pfile->LinkedNumber) && (pfile->LinkedNumber != (int)table_number)){
			EXTENT_FILE* pfile2 = &s_ExtentFilePool[pfile->LinkedNumber];

			if((pfile2->pExtentWindow != pfile->pExtentWindow) && (pfile2->pExtentWindow != pextent_window))
				pfile2->pExtentWindow->TableNumber--;
				pfile2->pExtentWindow->FileSize -= EXTENT_TABLE_SIZE;
				pfile2->pExtentWindow->TablesCount--;
		}
	}
	NDS_OS_ReleaseSemaphore(s_WindowSemaphore);
	return new_start_lba;
}

