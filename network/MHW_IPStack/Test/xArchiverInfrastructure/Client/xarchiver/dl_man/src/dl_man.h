
#ifndef _MP3_LIST_H
#define _MP3_LIST_H 1


typedef enum mp3_status_
        {
            NON_AVAIL,
            AVAILABLE,
			BOOKED_FOR_DOWNLOAD,
            DOWNLOAD_STARTING,
            DOWNLOADING,
            DOWNLOADED
        }
mp3_status ;

typedef struct mp3_record_
        {
            char name[20];
            char path[30];
            mp3_status status ;
            int download_percentage ;
        }
mp3_record ;

typedef struct record_dump_
        {
            int stam ;
        } rec_dump ;

#define RECORD_SIZE sizeof(mp3_record)

/*P2P Download support*/
int DLM_GetRecord(int index, mp3_record *buf);
int DLM_SetRecord(int index, mp3_record *buf);
int DLM_StartDownload(int index);
int DLM_EliminateEntry(int index);
XSTATUS DLM_PlayFile(int index, char *buf, int *len, int max_len);

/*XArchive support */
XSTATUS DLM_BackupPlannerEntry(XCATHANDLE cat_handle, XPROGHANDLE prog_handle,XBOOL include_str_file);
XSTATUS DLM_RestorePlannerEntry(void *ptr);
XSTATUS DLM_RestorePercentage(int *per);

/*XSpace support*/
XSTATUS DLM_RestoreNewFile(XCATHANDLE cat_handle);
XSTATUS DLM_NewFilePercentage(int *per);

/*Streaming support*/
XSTATUS DLM_StartStreamToBuffers(char *buffer_1, int len);
XSTATUS DLM_WhichBufferIsReady(int *ready,int *size);
XSTATUS DLM_ReportPlayWriteRatio(float ratio);




#endif
