#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include <sys/types.h>
#include "errno.h"
#include "file_db.h"
#include "ara_defs.h"
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "ara_sock_utils.h"
#include "xtvfs_2_ara_api.h"
#include "xporting.h"
#include "ara_version.h"
#include "xdebug_ng.h"


#ifndef WIN32
//#include "unistd.h"
#include <pthread.h>
#endif

#ifdef WIN32 
#include "../../test/cunit/inc/stubs.h"
#else
#ifdef _POSIX
#include "../../test/cunit/inc/stubs.h"
#else
#include <sys/socket.h>
#endif
#endif



#define ARA_DISKPOWERUP_TIMEOUT 60

XDEBUG_DEFINE_VAR(ARAC)
XDEBUG_DEFINE_FILE("Xtvfs_2ara_api.c",ARAC)


XLONG cli_req_seq_num = 0;
static XLONG arac_init;
static unsigned long g_lastAccessedTime;

PRVFUNC XCHAR *AraReqToStr(XLONG req_id);



#if 0
PRVFUNC XTVFSSTATUS AraMakeFileObjStatReq(	XLONG req_id,
											XLONG reply_id,
											xtvfsStatusObject *statobj, 
											XCHAR *pattern);

void debug_dump_client_request(client_request *req);
void debug_dump_client_request(client_request *req)
{
	NDS_ARA_DEBUG("    cmd        :%d\n", req->cmd);
	NDS_ARA_DEBUG("    file_name  :%s\n", req->file_name);
	NDS_ARA_DEBUG("    new_name   :%s\n", req->new_name);
	NDS_ARA_DEBUG("    mode       :%d\n", req->mode);
	NDS_ARA_DEBUG("    offset     :%d\n", req->offset);
	NDS_ARA_DEBUG("    whence     :%d\n", req->whence);
	NDS_ARA_DEBUG("    len        :%d\n", req->len);
	NDS_ARA_DEBUG("    ret_errno  :%d\n", req->ret_errno);
	NDS_ARA_DEBUG("    retval     :%d\n", req->retval);
}
#endif

PUBFUNC XLONG SendClientData(void *pdata, XLONG len)
{
	XDEBUG_DEFINE_FUNC(SendClientData)

	XLONG retval = 0,bytes_send;
	XLONG sockfd;

	XDEBUG_APIENTER_2(0u,"SendClientData pdata:%d len:%d",pdata,len); 

#if 0
	sockfd = GetFdByThread(pthread_self());
#else
	sockfd = GetFdByThread( X_NDS_OS_Get_Task_Handle() );
#endif

	if(sockfd < 0)
	{
		XDEBUG_ASSERT_ZERO("Send client data was called before send client request");
	}
	
	retval = SendData(sockfd, pdata, len,&bytes_send);

	if ( ARA_OK != retval )
	{
	
		if ( ARA_PEER_SOCKET_CLOSED == retval )
		{
			retval = ARA_NETWORK_DOWN;
		}

#if 0
		if ( ( retval == ARA_REQUEST_TIMEOUT )
			||( retval == ARA_NETWORK_DOWN ))
#endif /* 0 */
		{
			/*Close  the socket */
			XDEBUG_LOW_REPORT_0(0u,"Remove the FD and close the socket");

			RemoveFdByThread(X_NDS_OS_Get_Task_Handle());
		}

		XDEBUG_LOW_REPORT_2(0u,"araC: SendClientRequest write_request failed could write only %d byte from %d bytes\n", retval, len);
	}
	return retval;
}
 XLONG numberofcalls = 0; /*TODO : remove only for testing*/

PUBFUNC XLONG SendClientRequest(client_request *pcdata, XLONG len)
{
	XDEBUG_DEFINE_FUNC(SendClientRequest)
	
	XLONG retval = 0,bytes_send;
	XLONG sockfd;


	XDEBUG_APIENTER_3(0u,"SendClientRequest pcdata:%d len:%d Seq no:%d",pcdata,len,cli_req_seq_num); 
#if 0
	retval = GetSockFdByPath(pcdata->creq.fdata.file_name,pthread_self(),&sockfd);
#else
	retval = GetSockFdByPath((XSTRING)pcdata->creq.fdata.file_name,X_NDS_OS_Get_Task_Handle(),&sockfd);
#endif
	

	if ( ARA_OK == retval ) 
	{
		pcdata->seq_num = cli_req_seq_num;
		
		retval = SendData(sockfd, pcdata, len,&bytes_send); 
		
		if ( ARA_OK != retval )
		{
			if ( ARA_PEER_SOCKET_CLOSED == retval )
			{
				retval = ARA_NETWORK_DOWN;
			}

#if 0
			if ( ( retval == ARA_REQUEST_TIMEOUT )
				||( retval == ARA_NETWORK_DOWN ))
#endif /* 0 */
			{
				/*Close  the socket */
				XDEBUG_LOW_REPORT_0(0u,"Remove the FD and close the socket");
			
				RemoveFdByThread(X_NDS_OS_Get_Task_Handle());
			}


			XDEBUG_LOW_REPORT_2(0u,"araC: SendClientRequest write_request failed could write only %d byte from %d bytes\n", retval, len);

			/*TODO:Need to modify this error code*/
		}
		else
		{
			cli_req_seq_num++;
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"Send client request failed\n");
	}
		
	return retval;
}

PUBFUNC XLONG ReadServerResponse(void *pcdata, XLONG len)
{
	XDEBUG_DEFINE_FUNC(ReadServerResponse)

	XLONG retval = ARA_OK;
	XLONG bytes_recv;
	XLONG sockfd = -1;

	XDEBUG_APIENTER_2(0u,"ReadServerResponse pcdata:%d len:%d",pcdata,len); 
#if 0
	if ((sockfd = GetFdByThread(pthread_self())) < 0)
#else
	if ((sockfd = GetFdByThread(X_NDS_OS_Get_Task_Handle())) < 0)
#endif

	{
		XDEBUG_LOW_REPORT_2(0u,"araC: No descriptor available to read data sockfd :%d, thread_id :%d\n",sockfd, (XLONG)X_NDS_OS_Get_Task_Handle());
		return ARA_ERROR;
	}

	XDEBUG_LOW_REPORT_2(0u,"-->araC: Waiting for %d bytes from server on sfd:%d\n", len, sockfd);

	if ( len > 0 )
	{
		retval = ReceiveData(sockfd, pcdata, len,&bytes_recv);

		if ( ARA_OK != retval )
		{
			if ( ARA_PEER_SOCKET_CLOSED == retval )
			{
				retval = ARA_NETWORK_DOWN;
			}
#if 0
			if ( ( retval == ARA_REQUEST_TIMEOUT )
				||( retval == ARA_NETWORK_DOWN ))
#endif /* 0 */
			{
				/*Close  the socket */
				XDEBUG_LOW_REPORT_0(0u,"Remove the FD and close the socket");

				RemoveFdByThread(X_NDS_OS_Get_Task_Handle());
			}

			XDEBUG_LOW_REPORT_2(0u,"-->araC: Reading failed, retval :%d on sfd :%d\n", retval, sockfd);
		}
		else
		{
			g_lastAccessedTime = X_NDS_OS_Get_Time_In_Ticks(); 

			XDEBUG_LOW_REPORT_1(0u,"ReadServerResponse Success %d",retval);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araC: Reading failed Invalid input len:%d",len );
		retval = ARA_ERROR;
	}

	return retval;
}

typedef struct ara_req_2_str_t
{
	XLONG req;
	XCHAR request[124];
}ara_req_2_str;

ara_req_2_str map_table[] = {
	{OPEN_REQUEST, "OPEN_REQUEST" },
	{OPEN_REPLY, "OPEN_REPLY" },
	{READ_REQUEST, "READ_REQUEST" },
	{READ_REPLY, "READ_REPLY" },
	{WRITE_REQUEST, "WRITE_REQUEST" },
	{WRITE_REPLY, "WRITE_REPLY" },
	{LSEEK_REQUEST, "LSEEK_REQUEST" },
	{LSEEK_REPLY, "LSEEK_REPLY" },
	{CLOSE_REQUEST, "CLOSE_REQUEST" },
	{CLOSE_REPLY, "CLOSE_REPLY" },
	{DELETE_REQUEST, "DELETE_REQUEST" },
	{DELETE_REPLY, "DELETE_REPLY" },
	{RENAME_REQUEST, "RENAME_REQUEST" },
	{RENAME_REPLY, "RENAME_REPLY" },
	{GET_SIZE_REQUEST, "GET_SIZE_REQUEST" },
	{GET_SIZE_REPLY, "GET_SIZE_REPLY" },
	{FLUSH_REQUEST, "FLUSH_REQUEST" },
	{FLUSH_REPLY, "FLUSH_REPLY" },
	{GET_STAT_REQUEST, "GET_STAT_REQUEST" },
	{GET_STAT_REPLY, "GET_STAT_REPLY" },
	{ISDIR_REQUEST, "ISDIR_REQUEST" },
	{ISDIR_REPLY, "ISDIR_REPLY" },
	{GET_DIR_SIZE_REQUEST, "GET_DIR_SIZE_REQUEST" },
	{GET_DIR_SIZE_REPLY, "GET_DIR_SIZE_REPLY" },
	{RM_DIR_REQUEST, "RM_DIR_REQUEST" },
	{RM_DIR_REPLY, "RM_DIR_REPLY" },
	{MK_DIR_REQUEST, "MK_DIR_REQUEST" },
	{MK_DIR_REPLY, "MK_DIR_REPLY" },
	{GET_CWD_REQUEST, "GET_CWD_REQUEST" },
	{GET_CWD_REPLY, "GET_CWD_REPLY" },
	{GET_FIRST_REQUEST, "GET_FIRST_REQUEST" },
	{GET_FIRST_REPLY, "GET_FIRST_REPLY" },
	{GET_NEXT_REQUEST, "GET_NEXT_REQUEST" },
	{GET_NEXT_REPLY, "GET_NEXT_REPLY" },
	{GET_DONE_REQUEST, "GET_DONE_REQUEST" },
	{GET_DONE_REPLY, "GET_DONE_REPLY" },
	{0, "NULL"} 
};


PRVFUNC XCHAR *AraReqToStr(XLONG req_id)
{
	XDEBUG_DEFINE_FUNC(AraReqToStr)

	XLONG i = 0;

	XDEBUG_APIENTER_1(0u,"AraReqToStr ReqID:%d",req_id); 

	for (i = 0; map_table[i].req != 0; i++)
	{
		if (map_table[i].req == req_id)
			return (map_table[i].request);
	}
	
	XDEBUG_LOW_REPORT_0(0u,"AraReqToStr failed");
	return NULL;
}
PUBFUNC XLONG AracTerm()
{

  XDEBUG_DEFINE_FUNC(AracInit)

  XDEBUG_APIENTER_0(0u,"AracTerm"); 
  /*Dummy cal*/

  arac_init = 0;

  return 0;
}


#if 0
PRVFUNC XLONG AraMakeFileOperationReq(
		XLONG req_id,
		XLONG reply_id,
		XLONG fd, 
		XCHAR *pfn,
		xtvfsMode mode,
		XI64 *offset, 
		XFS_SEEK_MODE whence,
		XI64 *newoffset,
		XCHAR *pbuff,
		XLONG rlen,
		XLONG *bytesLen
		)
{
	XDEBUG_DEFINE_FUNC(AraMakeFileOperationReq)

	client_request cdata;
	file_info fdata;
	file_info *fcb = &fdata;
	XLONG retval = 0;

	XDEBUG_APIENTER_10(0u,"AraMakeFileOperationReq ReqID[%d] rplID[%d] fd[%d] pfn[%d] Mode[%d] Offset[%d] Whence[%d] NewOffset[%d] pBuf[%d] rlen[%d]",
						req_id,reply_id,fd,pfn,mode,offset,whence,newoffset,pbuff,rlen); 


	XDEBUG_LOW_REPORT_1(0u,"-->araC: %s", AraReqToStr(req_id));

	memset(&fdata, 0, sizeof(file_info));
	memset(&cdata, 0, sizeof(client_request));

	if (req_id == OPEN_REQUEST)
	{
		strcpy(fcb->file_name, pfn);
		fcb->mode = mode;
	}
	else
	/*	if (fd != 0)*/ /*TODO: Why is this check required? Ask Bhagavan*/
	{
		if ((fcb = FdCheck(fd)) == NULL)
		{
			XDEBUG_LOW_REPORT_1(0u,"-->araC: Invalid file handle :%d", fd);

			return -1;
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"-->araC:file %s in 0x%x mode\n", fcb->file_name, (XLONG)fcb->mode);

	cdata.cmd = req_id;
	strcpy(cdata.creq.fdata.file_name, fcb->file_name);
	cdata.creq.fdata.mode = fcb->mode;
	cdata.creq.fdata.rfd = fcb->rfd;

	if (offset != NULL)
		cdata.creq.fdata.offset = *offset;

	cdata.creq.fdata.whence = whence;
	cdata.creq.fdata.len = rlen;

	if ((retval = SendClientRequest(&cdata, sizeof(client_request))) != ARA_OK)
	{

		XDEBUG_LOW_REPORT_1(0u,"-->araC: *** %s FAIL in sending request ***\n", 
			AraReqToStr(req_id));

		return retval;
	}

	if (req_id == WRITE_REQUEST)
	{
		if ((retval = SendClientData(pbuff, rlen)) != ARA_OK )
		{

			XDEBUG_LOW_REPORT_2(0u,"-->araC1: *** %s FAIL in write data request ***:%d\n", AraReqToStr(req_id), fcb->rfd);

			return retval;
		}
	}

	memset(&cdata, 0, sizeof(client_request));

	if (( retval = ReadServerResponse((XCHAR *)&cdata, sizeof(client_request))) != ARA_OK)
	{

		XDEBUG_LOW_REPORT_1(0u,"-->araC: *** %s FAIL in read response ***\n", 
				AraReqToStr(req_id));

		return retval;
	}

	if (cdata.cmd != reply_id)
	{
		XDEBUG_LOW_REPORT_2(0u,"*** araC:Waiting for :%s got %s ***\n", AraReqToStr(reply_id), AraReqToStr(cdata.cmd));

		XDEBUG_ASSERT_ZERO("This should  not occur");
		/*TODO:Need to check the error code*/
		return ARA_ERROR;

	}

	if (req_id == READ_REQUEST || req_id == WRITE_REQUEST) 
	{
		*bytesLen = cdata.creq.fdata.len;
		return (fcb->retval = cdata.creq.fdata.retval);
	}
	if (cdata.creq.fdata.retval != XTVFS_SUCCEED)
	{

		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** %s FAIL in retval :%d *** \n", 
				AraReqToStr(req_id),  
				cdata.creq.fdata.retval);
		return -1;
	}

	if (req_id == CLOSE_REQUEST || req_id == FLUSH_REQUEST) 
		return XTVFS_SUCCEED;/*TODO Replace with returned status*/

	if (req_id == LSEEK_REQUEST)
	{
		*newoffset = cdata.creq.fdata.newoffset;
		return XTVFS_SUCCEED;
	}

	if (req_id == GET_SIZE_REQUEST)
	{
		*offset = cdata.creq.fdata.fsize;
		return XTVFS_SUCCEED;
	}

	if (req_id == OPEN_REQUEST)
	{
		if ( NULL != offset )
		{
			*offset = cdata.creq.fdata.fsize;
		}	
	}

	return cdata.creq.fdata.rfd;
}
#else


PUBFUNC XLONG AraMakeFileOperationReq (	FILE_OPERATIONS_REQ *pFileOperation )
{
	XDEBUG_DEFINE_FUNC(AraMakeFileOperationReq)

	client_request cdata;
	file_info fdata;
	file_info *fcb = &fdata;
	XLONG retval = ARA_OK;

	XDEBUG_APIENTER_1(0u,"AraMakeFileOperationReq:%d",pFileOperation ); 

	if ( NULL != pFileOperation )
	{
		XLONG fd = 0;
		
		XDEBUG_LOW_REPORT_1(0u,"FileOperation ReqID:%s", AraReqToStr( pFileOperation -> ReqID ));

		memset(&fdata, 0, sizeof(file_info));
		memset(&cdata, 0, sizeof(client_request));

		if ( OPEN_REQUEST  == pFileOperation -> ReqID )
		{
			strcpy(	(char*)fcb->file_name,(char*)pFileOperation -> UnFileOpen.FileOpenReq . pfilename );

			fcb->mode = pFileOperation ->UnFileOpen.FileOpenReq . mode;
			cdata.creq.fdata.mode = fcb->mode;
		}
		else
		{
			if ( LSEEK_REQUEST == pFileOperation -> ReqID )
			{
				fd = pFileOperation ->UnFileOpen.FileSeekReq . fd; 

				cdata.creq.fdata.offset = pFileOperation ->UnFileOpen.FileSeekReq . Reqoffset;
				cdata.creq.fdata.whence = pFileOperation ->UnFileOpen.FileSeekReq . whence;
			}
			else if( ( READ_REQUEST == pFileOperation -> ReqID ) || ( WRITE_REQUEST == pFileOperation -> ReqID ) )
			{
				fd = pFileOperation ->UnFileOpen.FileRWReq . fd;
				cdata.creq.fdata.len = pFileOperation->UnFileOpen.FileRWReq.reqLen;
			}
			else if ( GET_SIZE_REQUEST  == pFileOperation-> ReqID )
			{
				fd = pFileOperation ->UnFileOpen.FileSizeReq . fd;
			}
			else if ( CLOSE_REQUEST  == pFileOperation-> ReqID )
			{
				fd = pFileOperation ->UnFileOpen.FileCloseReq. fd;
			}
			else
			{
				XCHAR *ReqStr;

				ReqStr = AraReqToStr( pFileOperation -> ReqID );
						
				XDEBUG_LOW_REPORT_1(0u,"Invalid FileOperation ReqID:%s", ReqStr );
			}

			if ((fcb = FdCheck(fd)) == NULL)
			{
				/*TODO:Invalid Filedescriptor Need to assign the Proper error code*/
				retval = ARA_ERROR;
			}
		}
		
		if ( ARA_OK == retval )
		{
			cdata.cmd = pFileOperation -> ReqID;
			strcpy( (char*)cdata.creq.fdata.file_name,(char*) fcb->file_name );
			cdata.creq.fdata.rfd = fcb->rfd;

			retval = SendClientRequest(&cdata, sizeof(client_request));

			if ( ARA_OK == retval )
			{
			
				if ( WRITE_REQUEST == pFileOperation -> ReqID )
				{
					retval = SendClientData( pFileOperation->UnFileOpen.FileRWReq.pbuffer, pFileOperation->UnFileOpen.FileRWReq.reqLen);
				}

				if ( ARA_OK == retval )
				{
					memset(&cdata, 0, sizeof(client_request));

					retval = ReadServerResponse((XCHAR *)&cdata, sizeof(client_request));

					if ( ARA_OK == retval )
					{
#ifdef WIN32
						if ( cdata.cmd == ( pFileOperation -> ReqID ) )
#else
						if ( cdata.cmd == ( pFileOperation -> ReqID + 1 ) )
#endif
						{

							if ( ( READ_REQUEST == pFileOperation -> ReqID ) || ( WRITE_REQUEST == pFileOperation -> ReqID ) ) 
							{
								pFileOperation ->UnFileOpen.FileRWReq . bytesLen = cdata.creq.fdata.len;
							}
						
							if ( ARA_OK == cdata.creq.fdata.retval )
							{
						
								if ( LSEEK_REQUEST == pFileOperation -> ReqID )
								{
									pFileOperation ->UnFileOpen.FileSeekReq . newoffset = cdata.creq.fdata.newoffset;
								}
						
								if ( GET_SIZE_REQUEST == pFileOperation -> ReqID )
								{
									pFileOperation ->UnFileOpen.FileSizeReq . FileSize = cdata.creq.fdata.fsize;
								}
						
								if ( OPEN_REQUEST == pFileOperation -> ReqID  ) 
								{
									pFileOperation -> UnFileOpen.FileOpenReq . newFd = cdata.creq.fdata.rfd;
									pFileOperation -> UnFileOpen.FileOpenReq. FileSize = cdata.creq.fdata.fsize;


									XDEBUG_LOW_REPORT_2(0u,"OPEN_REQUEST rfd :%d,fd :%d", 
										cdata.creq.fdata.rfd, pFileOperation -> UnFileOpen.FileOpenReq . newFd);

								}
							}
							else
							{
								/*TODO:Check  whether the error assiging was correct*/
					
								retval = cdata.creq.fdata.retval;
								XDEBUG_LOW_REPORT_1(0u,"SERVER Operation was failed:%d",cdata.creq.fdata.retval );
							}
						}
						else
						{
							/*TODO:Check  whether the new error is needed*/

							XDEBUG_ASSERT_ZERO("Command and reply ID are not same");
							XDEBUG_LOW_REPORT_3(0u,"SEQNO:%d,CommandID:%d and REPID:%d r Not same",cdata.seq_num,cdata.cmd,( pFileOperation -> ReqID + 1 ) );

							retval = ARA_ERROR;
						}
					}
					else
					{
						XDEBUG_LOW_REPORT_0(0u,"ReadServer response failed" );
					}
				}
				else
				{
					XDEBUG_LOW_REPORT_0(0u,"Send Client Data failed" );
				}
			}
			else
			{
				XDEBUG_LOW_REPORT_0(0u,"Send Client request failed" );
			}
		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u,"FD Check failed" );
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid Input for pFileOperation:%d",pFileOperation );
	}
	return retval;
}
#endif /* 0 */

PUBFUNC  XLONG ARAC_Open(XCHAR *filename, xtvfsMode mode,XI64 *pfilesize,XLONG *pfileHandle)
{
	XDEBUG_DEFINE_FUNC(ARAC_Open)

	FILE_OPERATIONS_REQ FileOperationReq; 
	XLONG fd;
	XLONG RetStatus = 0;


	XDEBUG_APIENTER_2(0u,"ARAC_Open Fname[%s] Mode[%d]",filename,mode ); 

	if ( ( NULL != filename)
		&&( NULL != pfileHandle ) )
	{
		FileOperationReq.ReqID = OPEN_REQUEST;
		FileOperationReq.UnFileOpen.FileOpenReq.mode = mode;
		FileOperationReq.UnFileOpen.FileOpenReq.pfilename = filename;/*TODO:Need to check whether need to allocate memory for filename*/
		
		RetStatus = AraMakeFileOperationReq( &FileOperationReq );
		
		if ( ARA_OK == RetStatus )
		{
			file_info fdata;
		
			strcpy((char*)fdata.file_name, (char*)filename);
		
			fdata.mode	= mode;
			fdata.rfd	= FileOperationReq.UnFileOpen . FileOpenReq .newFd;
			
			XDEBUG_LOW_REPORT_2(0u,"ARAC_Open rfd :%d,fd :%d", 
				fdata.rfd, FileOperationReq.UnFileOpen . FileOpenReq .newFd);


			/*TODO:Need to modify it may cause some err*/
			if ((fd = AddFcbToList(&fdata)) < 0)
			{
				XDEBUG_LOW_REPORT_3(0u,"-->araC: *** %s FAILED in adding fcb *** rfd :%d, fd :%d\n", 
					AraReqToStr(OPEN_REQUEST), fdata.rfd, fd);
			
				RetStatus =  ARA_ERROR;

			}
			else
			{
				*pfileHandle = fd;

				if ( pfilesize )
					*pfilesize= FileOperationReq.UnFileOpen . FileOpenReq . FileSize;
			}
		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u,"ARAC_OPEN failed" );
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"<ARAC_OPEN>Invalid Input Name:%d Hndl:%d",filename,pfileHandle );
		RetStatus = ARA_INVALID_PATH;
	}

	return RetStatus;
}

PUBFUNC XLONG ARAC_Close(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(ARAC_Close)

	FILE_OPERATIONS_REQ FileOperationReq; 
	XLONG RetStatus = 0;
	
	XDEBUG_APIENTER_1(0u,"ARAC_Close FD[%d]",fd ); 


	FileOperationReq.ReqID = CLOSE_REQUEST;
	FileOperationReq.UnFileOpen.FileCloseReq.fd=fd;

	RetStatus = AraMakeFileOperationReq( &FileOperationReq );

	if ( RemoveFcbFromList(fd) < 0)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** %s FAIL in removing fcb *** :%d\n", 
			AraReqToStr(CLOSE_REQUEST), fd);
	}
	return RetStatus;
}

PUBFUNC XTVFSSTATUS ARAC_Seek(xtvfsFile fd, XI64* offset, XFS_SEEK_MODE whence, 
		XI64* newoffset)
{
	XDEBUG_DEFINE_FUNC(ARAC_Seek)
		
	FILE_OPERATIONS_REQ FileOperationReq; 
	XLONG RetStatus = 0;

	XDEBUG_APIENTER_4(0u,"ARAC_Seek fd[%d] offset[%d] Whence[%d] NewOffset[%d]"
							,fd,offset,whence,newoffset); 
	
	FileOperationReq.ReqID = LSEEK_REQUEST;/*LSEEK_REPLY*/

	FileOperationReq.UnFileOpen.FileSeekReq. fd = fd;
	FileOperationReq.UnFileOpen.FileSeekReq. Reqoffset= *offset;
	FileOperationReq.UnFileOpen.FileSeekReq.whence= whence;
	
	RetStatus = AraMakeFileOperationReq( &FileOperationReq );

	if ( ARA_OK == RetStatus )
	{
		if( newoffset )
			*newoffset	= FileOperationReq.UnFileOpen.FileSeekReq.newoffset;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"ARAC_SEEK failed" );
	}
	return RetStatus;
}

PUBFUNC XLONG ARAC_Flush(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(ARAC_Flush)

	FILE_OPERATIONS_REQ FileOperationReq; 

	XLONG RetStatus = 0;

	XDEBUG_APIENTER_1(0u,"ARAC_Flush fd[%d]",fd); 

	FileOperationReq.ReqID=FLUSH_REQUEST;
	FileOperationReq.UnFileOpen.FileFlushReq.fd=fd;

	RetStatus = AraMakeFileOperationReq( &FileOperationReq );

	if ( ARA_OK != RetStatus )
	{
		XDEBUG_LOW_REPORT_0(0u,"ARAC_Flush failed" );
	}
	return RetStatus;
}

PUBFUNC XLONG ARAC_Read(XLONG fd, XCHAR *pbuff, XLONG rlen, XLONG * bytesRead)
{
	XDEBUG_DEFINE_FUNC(ARAC_Read)

	FILE_OPERATIONS_REQ FileOperationReq; 

	XLONG RetStatus = 0;

	XDEBUG_APIENTER_3(0u,"ARAC_Read fd[%d] pbuff[%d] rlen[%d]",fd,pbuff,rlen); 


	if ( ( NULL != pbuff )
			&&( NULL != bytesRead )
			&& ( 0 < rlen ))
	{
		XLONG tempLen,Readlen;

		FileOperationReq.ReqID = READ_REQUEST;/*READ_REPLY*/
		FileOperationReq.UnFileOpen.FileRWReq.fd=fd;
		
		tempLen = rlen;
		*bytesRead = 0;
		
		while ( 0 < tempLen )
		{
			if ( MAX_CHUNK_SIZE  < tempLen	)	
			{
				Readlen = MAX_CHUNK_SIZE;
			}
			else
			{
				Readlen = tempLen;
			}
		
			FileOperationReq.UnFileOpen.FileRWReq.pbuffer = pbuff;
			FileOperationReq.UnFileOpen.FileRWReq.reqLen = Readlen;
		
			RetStatus = AraMakeFileOperationReq( &FileOperationReq );

			if ( 0 != FileOperationReq.UnFileOpen.FileRWReq.bytesLen )
			{
				if ( ARA_OK == RetStatus )
				{
					RetStatus = ReadServerResponse((XCHAR *)pbuff, FileOperationReq.UnFileOpen.FileRWReq.bytesLen);
			
					if ( ARA_OK == RetStatus )	
					{
						pbuff += Readlen;
						tempLen  -= Readlen;
					}
					else				
					{
						XDEBUG_LOW_REPORT_0(0u,"ARAC_READ ReadServer Response Failed" );
						break;
					}
				}
				else
				{
					if ( ARA_OK == RetStatus )
					{
						rlen =0;
					}
					else if( XTVFS_E_EOF	== RetStatus)
					{
						XLONG Status;
						
						XDEBUG_LOW_REPORT_2(0u,"ARAC_READ EOF REQ:%d Avail:%d",Readlen,FileOperationReq.UnFileOpen.FileRWReq.bytesLen );
						Status = ReadServerResponse((XCHAR *)pbuff, FileOperationReq.UnFileOpen.FileRWReq.bytesLen);
						XDEBUG_LOW_REPORT_0(0u,"ARAC_READ END ");
					}

					XDEBUG_LOW_REPORT_0(0u,"ARAC_READ Failed" );
					break;
				}
			}
			else
			{
				XDEBUG_LOW_REPORT_0(0u,"ARAC_READ bytes 0" );
				rlen = 0;
				break;
			}
		}
		
		
		if ( ARA_OK == RetStatus )
		{
			*bytesRead = rlen;
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_3(0u,"Invalid Parameters Buff:%d bytes:%d len:%d",pbuff,bytesRead,rlen );
		RetStatus  = ARA_ERROR;
	}

	return RetStatus;
}

PUBFUNC XLONG ARAC_Write(XLONG fd, XCHAR *pbuff, XLONG len, XLONG *bytesWritten)
{
	XDEBUG_DEFINE_FUNC(ARAC_Write)
	
	FILE_OPERATIONS_REQ FileOperationReq = {0}; 
	XLONG RetStatus = 0;

    XDEBUG_APIENTER_3(0u,"ARAC_Write fd[%d] pbuff[%d] len[%d]",fd,pbuff,len); 
	
	if ( ( NULL != pbuff )
			&&( NULL != bytesWritten )
			&&( 0 < len ) )
	{
	
		XLONG tempLen,Wrlen;
		
		FileOperationReq.ReqID = WRITE_REQUEST;/*READ_REPLY*/
		FileOperationReq.UnFileOpen.FileRWReq.fd=fd;

		tempLen = len;
		*bytesWritten = 0;

		while( 0 < tempLen )
		{
			if ( MAX_CHUNK_SIZE  < tempLen	)	
			{
				Wrlen = MAX_CHUNK_SIZE;
			}
			else
			{
				Wrlen = tempLen;
			}

			FileOperationReq.UnFileOpen.FileRWReq.pbuffer = pbuff;
			FileOperationReq.UnFileOpen.FileRWReq.reqLen = Wrlen;
			
			RetStatus = AraMakeFileOperationReq( &FileOperationReq );
			
			if ( ARA_OK == RetStatus )
			{
				pbuff +=Wrlen;
				tempLen -= Wrlen; 
			}
			else
			{
				XDEBUG_LOW_REPORT_0(0u,"ARAC_WRITE Failed" );
				break;
			}
		}	

		if ( ARA_OK == RetStatus )
		{
			*bytesWritten = FileOperationReq.UnFileOpen.FileRWReq.bytesLen;
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_3(0u,"Invalid Parameters Buff:%d bytes:%d len:%d",pbuff,bytesWritten,len );
		RetStatus  = ARA_ERROR;
	}
	return RetStatus;
}

PUBFUNC XLONG ARAC_GetSize(XLONG fd, XI64 *size)
{
	XDEBUG_DEFINE_FUNC(ARAC_GetSize)

	FILE_OPERATIONS_REQ FileOperationReq; 

	XLONG RetStatus = 0;


	XDEBUG_APIENTER_2(0u,"ARAC_GetSize fd[%d] size[%d]",fd,size); 

	FileOperationReq.ReqID = GET_SIZE_REQUEST;/*GET_SIZE_REPLY*/
	FileOperationReq.UnFileOpen.FileSizeReq.fd=fd;

	RetStatus = AraMakeFileOperationReq( &FileOperationReq );

	if ( ARA_OK == RetStatus )
	{
		if ( size )/*TODO:We need to move the condition check*/
			*size =FileOperationReq.UnFileOpen.FileSizeReq.FileSize;
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"ARAC_GetSize Failed" );
	}	
	return RetStatus;
}
PUBFUNC XLONG AraMakeFileControlReq( /*TODO: Why do we need to differentiate between file control and file op request? ask Bhagavan*/
		XLONG req_id,
		XLONG reply_id,
		XCHAR *filename, 
		XCHAR *newfile, 
		XTVFSFileStatus *info, 
		XLONG *b_dir, 
		XI64 *DirSize)
{
	XDEBUG_DEFINE_FUNC(AraMakeFileControlReq)

	client_request cdata;
	XLONG retval = 0;

	XDEBUG_APIENTER_7(0u,"AraMakeFileControlReq ReqID[%d] RepID[%d] FileName[%s] NewFname[%s] info[%d] d_dir[%d] DirSize[%d]",
							req_id,
							reply_id,
							filename,
							newfile,
							info,
							b_dir, 
							DirSize); 


	XDEBUG_LOW_REPORT_0(0u,"\n");
	XDEBUG_LOW_REPORT_2(0u,"-->araC:Got %s file/path :%s\n", AraReqToStr(req_id),
		 filename);

	memset(&cdata, 0, sizeof(client_request));

	cdata.cmd = req_id;
	strcpy((char*)cdata.creq.fdata.file_name, (char*)filename);

	if (newfile != NULL)
		strcpy((char*)cdata.creq.fdata.new_name, (char*)newfile);

	if ((retval = SendClientRequest(&cdata, sizeof(client_request))) != ARA_OK)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** %s FAIL in sending request *** %s\n", 
			AraReqToStr(req_id), filename);
	
		return retval;
	}

	memset(&cdata, 0, sizeof(client_request));

	if ((retval = ReadServerResponse((XCHAR *)&cdata, sizeof(client_request))) != ARA_OK)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** %s FAIL in reading response *** %s\n", 
			AraReqToStr(req_id), filename);

		return retval;
	}

#ifdef WIN32
	if (cdata.cmd != ( reply_id - 1 ))
#else
	if (cdata.cmd != reply_id)
#endif
	{
		XDEBUG_LOW_REPORT_2(0u,"*** araC: Waiting for %s got %s ***\n", 
			AraReqToStr(reply_id), AraReqToStr(cdata.cmd));

		XDEBUG_ASSERT_ZERO("This should  not occur");
		return ARA_ERROR;
	}

	if (req_id == GET_STAT_REQUEST)
		*info = cdata.creq.fstat.file_stat;

#if 0
	if (req_id == ISDIR_REQUEST)
		*b_dir = cdata.creq.fdata.retval;
#endif /* 0 */

	if (req_id == GET_DIR_SIZE_REQUEST)
		*DirSize = cdata.creq.fdata.fsize;

#if 0
	if (cdata.creq.fdata.retval < 0)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** %s FAIL retval :%d ***\n", 
			AraReqToStr(req_id), cdata.creq.fdata.retval);
	
		return cdata.creq.fdata.retval;
	}

	XDEBUG_LOW_REPORT_2(0u,"-->araC: *** %s SUCCESS *** file %s\n", 
			AraReqToStr(req_id), cdata.creq.fdata.file_name);

	return XTVFS_SUCCEED;
#endif /* 0 */

	return cdata.creq.fdata.retval;
}

PUBFUNC XLONG ARAC_Delete(XCHAR *filename)
{
	XDEBUG_DEFINE_FUNC(ARAC_Delete)

	XDEBUG_APIENTER_1(0u,"ARAC_Delete FName[%s]",filename ); 

	return AraMakeFileControlReq(DELETE_REQUEST, DELETE_REPLY, filename, 
		NULL, NULL, NULL, NULL);
}

PUBFUNC XLONG ARAC_Rename(XCHAR *filename, XCHAR *newfile)
{
	XDEBUG_DEFINE_FUNC(ARAC_Rename)

	XDEBUG_APIENTER_2(0u,"ARAC_Rename FName[%s] FName[%s]",filename,newfile ); 

	return AraMakeFileControlReq(RENAME_REQUEST, RENAME_REPLY, filename, 
		newfile, NULL, NULL, NULL);
}

PUBFUNC XLONG ARAC_GetStat(XCHAR *filename, XTVFSFileStatus *info)
{
	XDEBUG_DEFINE_FUNC(ARAC_GetStat)

	XDEBUG_APIENTER_2(0u,"ARAC_GetStat FName[%s] info[%d]",filename,info ); 

	return AraMakeFileControlReq(GET_STAT_REQUEST, GET_STAT_REPLY, 
		filename, NULL, info, NULL, NULL);
}

PRVFUNC XULONG clientStartStreaminSession(char * path)
{
	  char *charPtr;
	  XLONG retVal;
	
	  charPtr = strrchr((char*)path,'\\');
	
	  if( charPtr == NULL )
	  {
		retVal = 1; /*This is not a stream dir path*/
	  }
	  else
	  {
		retVal = 0;/*This is the stream folder path*/
	  }
	  return retVal;
}

PUBFUNC XTVFSSTATUS ARAC_IsDir(XCHAR *path, XLONG *b_dir)
{
	XDEBUG_DEFINE_FUNC(ARAC_IsDir)

	client_request cdata;
	XLONG retval = 0;
	XLONG sockfd = -1;
	struct timeval tv;
	unsigned long currentTime = 0;
	
	*b_dir = XFALSE;
	
	XDEBUG_APIENTER_2(0u,"ARAC_IsDir Path[%s] b_Dir[%d]",path,b_dir ); 
 	XDEBUG_LOW_REPORT_3(0u,"-->%d:araC:%d got req to is_dir path :%s\n", (XLONG)X_NDS_OS_Get_Task_Handle(), cli_req_seq_num, path);
	
	
	
	currentTime = X_NDS_OS_Get_Time_In_Ticks();



	memset(&cdata, 0, sizeof(client_request));
	if(clientStartStreaminSession(path))
	{
		if(currentTime-g_lastAccessedTime > (X_NDS_OS_Time_Tick_Per_Sec()*TCP_KEEPALIVE_IDLE))
		{
			/*We remove all connected socket fd's which are older than the server tcp
			timeout. This is because we have no mechanism to know the state of the 
			connected fd's on the server*/
			g_lastAccessedTime = currentTime;
			RemoveFdByThread(X_NDS_OS_Get_Task_Handle());
			XDEBUG_LOW_REPORT_0(0u,"Removed Stale socket fd's");
		}
	}
	cdata.cmd = ISDIR_REQUEST;
	strcpy((char*)cdata.creq.fdata.file_name,(char*) path);

	if ((retval = SendClientRequest(&cdata, sizeof(client_request))) != ARA_OK)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** ISDIR FAILED in SendClientRequest **** :%d path :%s\n", cli_req_seq_num, path);

		return retval;
	}

	memset(&cdata, 0, sizeof(client_request));

	if ((retval =ReadServerResponse((XCHAR *)&cdata, sizeof(client_request)) )!= ARA_OK)
	{

		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** ISDIR FAILED in ReadServerResponse **** :%d path :%s\n", cli_req_seq_num, path);
		return retval;
	}


#ifdef WIN32
	if (cdata.cmd != ( ISDIR_REPLY - 1 ))
#else
	if (cdata.cmd != ISDIR_REPLY)
#endif
	{

		XDEBUG_LOW_REPORT_3(0u,"*****araC:%d waiting for ISDIR_REPLY :%d got %d*****\n", cdata.seq_num, ISDIR_REPLY, cdata.cmd);

		XDEBUG_ASSERT_ZERO("This should  not occur");

	        return -1;
	}

	if ( XTVFS_E_POWER == cdata.creq.fdata.ret_errno )
	{

		XDEBUG_LOW_REPORT_3(0u,"Waiting for disk powerup:%d path :%s Err:%d\n", cli_req_seq_num, path,cdata.creq.fdata.ret_errno);

		if ((sockfd = GetFdByThread(X_NDS_OS_Get_Task_Handle())) < 0)
		{
			XDEBUG_LOW_REPORT_2(0u,"araC: No descriptor available to read data sockfd :%d, thread_id :%d\n",sockfd, (XLONG)X_NDS_OS_Get_Task_Handle());
			return ARA_ERROR;
		}

		tv.tv_sec = ARA_DISKPOWERUP_TIMEOUT;
		tv.tv_usec = TCP_CLIENT_TIMEOUT_MSECS;

		/*Increase the socket timeout value to 60Seconds*/
		setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
		setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (struct timeval *)&tv,sizeof(struct timeval));


		memset(&cdata, 0, sizeof(client_request));

		/*Read the server again*/
		if ((retval =ReadServerResponse((XCHAR *)&cdata, sizeof(client_request)) )!= ARA_OK)
		{

			XDEBUG_LOW_REPORT_3(0u,"-->araC: *** ISDIR FAILED in ReadServerResponse **** :%d path :%s Err:%d\n", cli_req_seq_num, path,cdata.creq.fdata.ret_errno);
			return retval;
		}


		/*Reset the socket timeout values*/

		tv.tv_sec = TCP_CLIENT_TIMEOUT_SECS;
		tv.tv_usec = TCP_CLIENT_TIMEOUT_MSECS;

		setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (struct timeval *)&tv,sizeof(struct timeval));
		setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (struct timeval *)&tv,sizeof(struct timeval));


#ifdef WIN32
		if (cdata.cmd != ( ISDIR_REPLY - 1 ))
#else
		if (cdata.cmd != ISDIR_REPLY)
#endif
		{

			XDEBUG_LOW_REPORT_3(0u,"*****araC:%d waiting for ISDIR_REPLY :%d got %d*****\n", cdata.seq_num, ISDIR_REPLY, cdata.cmd);

			XDEBUG_ASSERT_ZERO("This should  not occur");

				return -1;
		}

	}


	if (cdata.creq.fdata.ret_errno != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araC: *** ISDIR FAILED in **** :%d path :%s", cli_req_seq_num, path);
		return cdata.creq.fdata.ret_errno;
	}

	XDEBUG_LOW_REPORT_3(0u,"-->araC: *** ISDIR SUCCESS *** path :%s retval %d errno :%d", cdata.creq.fdata.file_name, cdata.creq.fdata.retval, cdata.creq.fdata.ret_errno);

	*b_dir = cdata.creq.fdata.retval;

	return cdata.creq.fdata.ret_errno;

}

#if 0
XTVFSSTATUS ARAC_IsDir(XCHAR *path, XLONG *b_dir)
{
	return AraMakeFileControlReq(ISDIR_REQUEST, ISDIR_REPLY, path, 
		NULL, NULL, b_dir, NULL);
}
#endif

PUBFUNC XTVFSSTATUS ARAC_GetDirSize(XCHAR *DirectoryPath,XI64 *DirSize)
{
	XDEBUG_DEFINE_FUNC(ARAC_GetDirSize)

	XDEBUG_APIENTER_2(0u,"ARAC_GetDirSize DirPath[%s] b_Dir[%d]"
										,DirectoryPath
										,DirSize ); 

	return AraMakeFileControlReq(GET_DIR_SIZE_REQUEST, GET_DIR_SIZE_REPLY, 
		DirectoryPath, NULL, NULL, NULL, DirSize);
}

PUBFUNC XTVFSSTATUS ARAC_RmDir(XCHAR *path)
{
	XDEBUG_DEFINE_FUNC(ARAC_RmDir)

	XDEBUG_APIENTER_1(0u,"ARAC_RmDir Path[%s]",path ); 

	return AraMakeFileControlReq(RM_DIR_REQUEST, RM_DIR_REPLY, path, 
		NULL, NULL, NULL, NULL);
}

PUBFUNC XTVFSSTATUS ARAC_MkDir(XCHAR *path)
{
	XDEBUG_DEFINE_FUNC(ARAC_MkDir)

	XDEBUG_APIENTER_1(0u,"ARAC_MkDir Path[%s]",path ); 

	return AraMakeFileControlReq(MK_DIR_REQUEST, MK_DIR_REPLY, path, 
		NULL, NULL, NULL, NULL);
}

#if 0

PRVFUNC XTVFSSTATUS AraMakeFileObjStatReq(
		XLONG req_id,
		XLONG reply_id,
		xtvfsStatusObject *statobj, 
		XCHAR *pattern)
{
	XDEBUG_DEFINE_FUNC(AraMakeFileObjStatReq)

	client_request cdata;
	XLONG retval = 0;

	XDEBUG_APIENTER_4(0u,"AraMakeFileObjStatReq ReqID[%d] ReplyID[%d] StatObj[%d] Pattern[%s]",
											req_id,
											reply_id,
											statobj,
											pattern ); 


	XDEBUG_LOW_REPORT_0(0u,"\n");
 	XDEBUG_LOW_REPORT_1(0u,"-->araC:Got %s \n", AraReqToStr(req_id));
	
	memset(&cdata, 0, sizeof(client_request));

	cdata.cmd = req_id;
	cdata.creq.ddata.statobj = *statobj;

	if (req_id == GET_FIRST_REQUEST)
		strcpy((char*)cdata.creq.ddata.pattern,(char*) pattern);

	if ((retval = SendClientRequest(&cdata, sizeof(client_request))) != ARA_OK)
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araC: *** %s FAIL in sending request ***\n", 
			AraReqToStr(req_id));

		return retval;
	}

	memset(&cdata, 0, sizeof(client_request));

	if ((retval = ReadServerResponse((XCHAR *)&cdata, sizeof(client_request)) )!= ARA_OK)
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araC: *** %s FAIL reading server response ***\n", 
			AraReqToStr(req_id));

		return retval;
	}

	if (cdata.cmd != reply_id)
	{
		XDEBUG_LOW_REPORT_2(0u,"*** araC: Waiting for %s got %s ***\n", 
			AraReqToStr(reply_id), AraReqToStr(cdata.cmd));

		XDEBUG_ASSERT_ZERO("This should  not occur");
		return -1;
	}

	if (cdata.creq.ddata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araC: *** %s FAIL ***\n", AraReqToStr(req_id));
		return -1;
	}

	*statobj = cdata.creq.ddata.statobj;
	
	XDEBUG_LOW_REPORT_1(0u,"-->araC: *** %s SUCCESS ***\n", AraReqToStr(req_id));

	return cdata.creq.ddata.retval;
}


PUBFUNC XLONG ARAC_Flush(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(ARAC_Flush)

	FILE_OPERATIONS_REQ FileOperationReq; 

	XLONG RetStatus = 0;

	XDEBUG_APIENTER_1(0u,"ARAC_Flush fd[%d]",fd); 

	FileOperationReq.ReqID=FLUSH_REQUEST;
	FileOperationReq.UnFileOpen.FileFlushReq.fd=fd;

	RetStatus = AraMakeFileOperationReq( &FileOperationReq );

	if ( ARA_OK != RetStatus )
	{
		XDEBUG_LOW_REPORT_0(0u,"ARAC_Flush failed" );
	}
	return RetStatus;
}

PUBFUNC XTVFSSTATUS ARAC_GetCwd(XCHAR *path)
{
	XDEBUG_DEFINE_FUNC(ARAC_GetCwd)

	XDEBUG_APIENTER_1(0u,"ARAC_GetCwd Path[%s]",(path == NULL)?"NULL":path ); 

	return AraMakeFileControlReq(GET_CWD_REQUEST, GET_CWD_REPLY, path, 
		NULL, NULL, NULL, NULL);
}

PUBFUNC XTVFSSTATUS ARAC_GetFirst( xtvfsStatusObject *statobj, XCHAR *pattern)
{
	XDEBUG_DEFINE_FUNC(ARAC_GetFirst)

	XDEBUG_APIENTER_2(0u,"ARAC_GetFirst statobj[%d] pattern[%s]",statobj,pattern ); 

	return AraMakeFileObjStatReq(GET_FIRST_REQUEST, GET_FIRST_REPLY, 
		statobj, pattern);
}

PUBFUNC XTVFSSTATUS ARAC_GetNext(xtvfsStatusObject *statobj)
{
	XDEBUG_DEFINE_FUNC(ARAC_GetNext)

	XDEBUG_APIENTER_1(0u,"ARAC_GetNext statobj[%d]",statobj ); 

	return AraMakeFileObjStatReq(GET_NEXT_REQUEST, GET_NEXT_REPLY, 
		statobj, NULL);
}

PUBFUNC XTVFSSTATUS ARAC_GetDone(xtvfsStatusObject *statobj)
{
	XDEBUG_DEFINE_FUNC(ARAC_GetDone)

	XDEBUG_APIENTER_1(0u,"ARAC_GetDone statobj[%d]",statobj ); 

	return AraMakeFileObjStatReq(GET_DONE_REQUEST, GET_DONE_REPLY, 
		statobj, NULL);
}

#endif /* 0 */



PUBFUNC XLONG AracInit()
{
	XLONG ret_stat  = ARA_OK;
	XDEBUG_DEFINE_FUNC(AracInit)
	
#ifdef RUNTIME_XDEBUG_SUPPORT
	XDEBUG_REGISTER( ARAC,XFALSE,FULL_DEBUG,ARA_VERSION,XDEBUG_UNIT_TEST_NONE);
#else
	XDEBUG_REGISTER( ARAC,XTRUE,FULL_DEBUG,ARA_VERSION,XDEBUG_UNIT_TEST_NONE);
#endif

	XDEBUG_APIENTER_0(0u,"AracInit"); 

	if( 0 == arac_init )
	{
		FileDbInit();
		SockFdDbInit();
		arac_init  = 1;

	}
	else
	{
		XDEBUG_APIENTER_0(0u,"ARAC already initialized" ); 
		ret_stat = ARA_ERROR;
	}
	return ret_stat;
}
