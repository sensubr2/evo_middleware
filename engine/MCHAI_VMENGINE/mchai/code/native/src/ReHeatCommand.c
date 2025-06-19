#ifdef FEATURE_MCHAI_DEBUGGER
//#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef MHDK_STBS
#include "unistd.h"
#endif /* MHDK_STBS */
#include "type.h"
#include "jdwpdebug.h"

#define JVMDI_ERROR_NONE                 0
#define JVMDI_ERROR_NOT_IMPLEMENTED      99

#define BUF_SIZE 0x10000

char replyBuffer[BUF_SIZE];


unsigned char *reheat_buf = NULL;

char f_dcu_root[1024] = {0};
char gRHEFilePath[1024] = {0};

void ConvertToHost (const char *object_name, char *file_name);
void NewApplication(char* appFDRUrl);

#if defined(WIN32) ||defined (MHDK_STBS)
#define USE_REHEAT_FILE
void LoadRHEFile();
#endif


typedef struct
{
	unsigned char	length[4];
	unsigned char	id[4];
	unsigned char	flags;
	unsigned char	command_set;
	unsigned char	command;
	unsigned char	data[1024];
}tCommandPacket;


typedef struct
{
	unsigned char	length[4];
	unsigned char	id[4];
	unsigned char	flags;
	unsigned char	error_code[2];
	unsigned char	data[0x10000];
}tReplyPacket;


/* structure for returning line number information
 */

typedef struct {
    unsigned char start_location[8];
    unsigned char line_number[4];
} JVMDI_line_number_entry;

typedef struct {
    unsigned char start_location[8];   /* variable valid start_location */
    unsigned char length[4];           /* upto start_location+length */
    unsigned char name[4];             /* name in UTF8 */
    unsigned char signature[4];        /* type signature in UTF8 */
    unsigned char slot[4];             /* variable slot, see JVMDI_GetLocal*()  */
} JVMDI_local_variable_entry;

char* ReadString(const unsigned char* buf, int* pos);
void ProcessReHeatCommand(char* buf, int len, char** replyBuf, int* replyLen);


int reheatGetNumClasses(unsigned int *num_classes);
int reheatGetClassIDs(unsigned int *clazz);
int reheatGetLineNumberTable(unsigned int clsHash, unsigned int methHash, unsigned int methSig, int *entryCountPtr, JVMDI_line_number_entry *tablePtr);
int reheatGetLocalVariableTable(unsigned int clsHash, unsigned int methHash, unsigned int methSig, int *entryCountPtr, JVMDI_local_variable_entry *tablePtr, unsigned long* pDataLength);
int reheatGetSourceFileName(unsigned int clsHash, char *sourceNamePtr);
int reheatGetClassSignature(unsigned int clsHash, char *sigPtr);
int reheatGetFieldName(unsigned int clsHash, unsigned int field, char *namePtr);
int reheatGetMethodName(unsigned int clsHash, unsigned int methHash, unsigned int methSig, char *namePtr);
int reheatGetFieldNames(unsigned int clsHash, char *namePtr);
int reheatGetMethodNames(unsigned int clsHash, char *namePtr);
int reheatGetClassAccessFlags(unsigned int clsHash, unsigned short *access_flags);
int reheatGetFieldAccessFlags(unsigned int clsHash, unsigned int field, unsigned short *access_flags);
int reheatGetMethodAccessFlags(unsigned int clsHash, unsigned int methHash, unsigned int methSig,unsigned short *access_flags);

#ifdef USE_REHEAT_FILE

int  fstrrcpy(char* dstBuf, FILE *handle, long offset)
{
	char byte = 0;
	int i = 0;

	fseek(handle,offset,SEEK_SET);

	while(1)
	{
		fread(&byte,sizeof(byte),1,handle);
		if(byte)
		{
			dstBuf[i++] = byte;
		}
		else
		{
			dstBuf[i] = 0;
			break;
		}
	}

	return i;
}

static int Read4(const unsigned char* buf, int* pos)
{
	unsigned int var=0,ret=0;
	if(buf == reheat_buf)
	{
		fseek((FILE*)buf,(*pos),SEEK_SET);
		fread(&var, sizeof(var), 1, (FILE*)buf);
		(*pos) += 4;

		ret =  (var & (0x000000FF)) << 24;
		ret |= (var & (0x0000FF00)) << 8;
		ret |= (var & (0x00FF0000)) >> 8;
		ret |= (var & (0xFF000000)) >> 24;
	}
	else
	{
		ret  = ((int)buf[(*pos)++] & 0xFF) << 24;
		ret |= ((int)buf[(*pos)++] & 0xFF) << 16;
		ret |= ((int)buf[(*pos)++] & 0xFF) << 8;
		ret |= ((int)buf[(*pos)++] & 0xFF);
	}

	return (int)ret;
}

static short Read2(const unsigned char* buf, int* pos)
{
	unsigned short ret,var;
	if(buf == reheat_buf)
	{
		fseek((FILE*)buf,(*pos),SEEK_SET);
		fread(&var, sizeof(var), 1, (FILE*)buf);
		(*pos) += 2;

		ret =  (var & 0x00FF) <<8;
		ret |= (var & 0xFF00) >>8;
	}
	else
	{
		ret  = ((short)buf[(*pos)++] & 0xFF) << 8;
		ret |= ((short)buf[(*pos)++] & 0xFF);
	}

	return (short)ret;
}
#else
static int Read4(const unsigned char* buf, int* pos)
{
	int ret;
	ret  = ((int)buf[(*pos)++] & 0xFF) << 24;
	ret |= ((int)buf[(*pos)++] & 0xFF) << 16;
	ret |= ((int)buf[(*pos)++] & 0xFF) << 8;
	ret |= ((int)buf[(*pos)++] & 0xFF);

	return ret;
}

static short Read2(const unsigned char* buf, int* pos)
{
	short ret;
	ret  = ((short)buf[(*pos)++] & 0xFF) << 8;
	ret |= ((short)buf[(*pos)++] & 0xFF);

	return ret;
}
#endif
char* ReadString(const unsigned char* buf, int* pos)
{
	int strlength;
	char* string;

	strlength  = buf[(*pos)++] << 24;
	strlength |= buf[(*pos)++] << 16;
	strlength |= buf[(*pos)++] << 8;
	strlength |= buf[(*pos)++];

	string = (char*)malloc(strlength+1);

	memcpy(string, (char*)&buf[*pos], strlength);
	string[strlength] = 0;
	*pos += strlength;

	return string;
}



void ProcessReHeatCommand(char* buf, int len, char** replyBuf, int* replyLen)
{
	tCommandPacket* pCommandPacket = (tCommandPacket*)buf;
	tReplyPacket* replyPacket = (tReplyPacket*)replyBuffer;
	int length = 0;
	int readPos = 0;
	int error = JVMDI_ERROR_NOT_IMPLEMENTED;

	replyPacket->id[0] = pCommandPacket->id[0];
	replyPacket->id[1] = pCommandPacket->id[1];
	replyPacket->id[2] = pCommandPacket->id[2];
	replyPacket->id[3] = pCommandPacket->id[3];
	replyPacket->flags = 0x80;

	EPGE_DBG(("[JDWP] ProcessReHeatCommand : ID = %d",pCommandPacket->command));
	if(pCommandPacket->command_set == 65)
	{
		switch(pCommandPacket->command)
		{
		case 1:
			{
				//char* strAppRUL = ReadString(pCommandPacket->data, &readPos);
#if defined(WIN32) ||defined (MHDK_STBS)
				LoadRHEFile();
#endif
				//free(strAppRUL);
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 2:
			{
				unsigned long clsHash = Read4(pCommandPacket->data, &readPos);
				unsigned long methodHash = Read4(pCommandPacket->data, &readPos);
				unsigned long methodSig = Read4(pCommandPacket->data, &readPos);
				int entryCount;

				reheatGetLineNumberTable(clsHash, methodHash, methodSig, &entryCount, (JVMDI_line_number_entry*)&replyPacket->data[4]);

				replyPacket->data[0] = (entryCount >> 24) & 0xFF;
				replyPacket->data[1] = (entryCount >> 16) & 0xFF;
				replyPacket->data[2] = (entryCount >> 8) & 0xFF;
				replyPacket->data[3] = entryCount & 0xFF;

				length = 4 + entryCount*sizeof(JVMDI_line_number_entry);
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 3:
			{
				unsigned long clsHash = Read4(pCommandPacket->data, &readPos);
				unsigned long methodHash = Read4(pCommandPacket->data, &readPos);
				unsigned long methodSig = Read4(pCommandPacket->data, &readPos);
				int entryCount;
				unsigned long dataLength;

				reheatGetLocalVariableTable(clsHash, methodHash, methodSig, &entryCount, (JVMDI_local_variable_entry*)&replyPacket->data[4], &dataLength);

				replyPacket->data[0] = (entryCount >> 24) & 0xFF;
				replyPacket->data[1] = (entryCount >> 16) & 0xFF;
				replyPacket->data[2] = (entryCount >> 8) & 0xFF;
				replyPacket->data[3] = entryCount & 0xFF;

				length = 4 + dataLength;
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 4:
			{
				unsigned long clazz = Read4(pCommandPacket->data, &readPos);
				reheatGetSourceFileName(clazz, (char*)replyPacket->data);
				length = strlen((char*)replyPacket->data) + 1;
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 5:
			{
				unsigned long clazz = Read4(pCommandPacket->data, &readPos);
				reheatGetClassSignature(clazz, (char*)replyPacket->data);
				length = strlen((char*)replyPacket->data) + 1;
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 6:
			{
				unsigned long clsHash = Read4(pCommandPacket->data, &readPos);
				unsigned long field = Read4(pCommandPacket->data, &readPos);
				reheatGetFieldName(clsHash, field, (char*)replyPacket->data);
				length = strlen((char*)replyPacket->data) + 1;
				length += strlen((char*)&replyPacket->data[length]) + 1;
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 7:
			{
				unsigned long clsHash = Read4(pCommandPacket->data, &readPos);
				unsigned long methodHash = Read4(pCommandPacket->data, &readPos);
				unsigned long methodSig = Read4(pCommandPacket->data, &readPos);
				reheatGetMethodName(clsHash, methodHash, methodSig, (char*)replyPacket->data);
				length = strlen((char*)replyPacket->data) + 1;
				length += strlen((char*)&replyPacket->data[length]) + 1;
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 8:
			{
				unsigned long clazz = Read4(pCommandPacket->data, &readPos);
				length += reheatGetFieldNames(clazz, (char*)replyPacket->data);
				error = JVMDI_ERROR_NONE;
			}
			break;
		case 9:
			{
				unsigned long clazz = Read4(pCommandPacket->data, &readPos);
				length += reheatGetMethodNames(clazz, (char*)replyPacket->data);
				error = JVMDI_ERROR_NONE;
			}
			break;
		}
	}

	length += 11;

	replyPacket->error_code[0] = ((error >> 8) & 0xFF);
	replyPacket->error_code[1] = (error & 0xFF);
	replyPacket->length[0] = (length >> 24) & 0xFF;
	replyPacket->length[1] = (length >> 16) & 0xFF;
	replyPacket->length[2] = (length >> 8) & 0xFF;
	replyPacket->length[3] = length & 0xFF;

	*replyBuf  = (char*)replyPacket;
	*replyLen  = length;
}

int reheatGetNumClasses(unsigned int *num_classes)
{
	unsigned int nClassNameOffset;

	int file_offset = 0;

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nClassNameOffset = Read4(reheat_buf, &file_offset);

	if(nClassNameOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nClassNameOffset;
	*num_classes = Read4(reheat_buf, &file_offset);

	return JVMDI_ERROR_NONE;
}

int reheatGetClassIDs(unsigned int *clazz)
{
	unsigned int nClassNameOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nClassNameOffset = Read4(reheat_buf, &file_offset);

	if(nClassNameOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nClassNameOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		clazz[nClassPos] = Read4(reheat_buf, &file_offset);
		Read4(reheat_buf, &file_offset);
	}

	return JVMDI_ERROR_NONE;
}

int reheatGetLineNumberTable(unsigned int clsHash, unsigned int methHash, unsigned int methSig, int *entryCountPtr, JVMDI_line_number_entry *tablePtr)
{
	unsigned int nLineNumberTableOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;
	unsigned int nLineNumbers = 0;
#ifdef USE_REHEAT_FILE
	unsigned char var;
#endif
       unsigned int nMethodHash;
       unsigned int nMethodSig;

	int file_offset = 0;

	nLineNumberTableOffset = Read4(reheat_buf, &file_offset);

	if(nLineNumberTableOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nLineNumberTableOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClsHash;
		unsigned int nMethodsOffset;

		nClsHash = Read4(reheat_buf, &file_offset);
		nMethodsOffset = Read4(reheat_buf, &file_offset);

		if(nClsHash == clsHash)
		{
			unsigned int nNumMethodIDs;
			unsigned int nMethodPos;

			file_offset = nMethodsOffset;
			nNumMethodIDs = Read4(reheat_buf, &file_offset);

			for(nMethodPos = 0; nMethodPos < nNumMethodIDs; ++nMethodPos)
			{

				//unsigned int nLineNumberTableOffset;

				nMethodHash = Read4(reheat_buf, &file_offset);
				nMethodSig = Read4(reheat_buf, &file_offset);
				nLineNumberTableOffset = Read4(reheat_buf, &file_offset);

				if((nMethodHash == methHash) && (nMethodSig == methSig))
				{
					unsigned int nLineNumberPos;

					file_offset = nLineNumberTableOffset;
					nLineNumbers = Read2(reheat_buf, &file_offset);

					for(nLineNumberPos = 0; nLineNumberPos < nLineNumbers; ++nLineNumberPos)
					{
						tablePtr[nLineNumberPos].start_location[0] = 0;
						tablePtr[nLineNumberPos].start_location[1] = 0;
						tablePtr[nLineNumberPos].start_location[2] = 0;
						tablePtr[nLineNumberPos].start_location[3] = 0;
						tablePtr[nLineNumberPos].start_location[4] = 0;
						tablePtr[nLineNumberPos].start_location[5] = 0;
#ifdef USE_REHEAT_FILE
						fseek((FILE*)reheat_buf,file_offset,SEEK_SET);
						fread(&var, sizeof(var), 1, (FILE*)reheat_buf);
						tablePtr[nLineNumberPos].start_location[6] = var;
						file_offset++;

						fseek((FILE*)reheat_buf,file_offset,SEEK_SET);
						fread(&var, sizeof(var), 1, (FILE*)reheat_buf);
						tablePtr[nLineNumberPos].start_location[7] = var;
						file_offset++;
#else
						tablePtr[nLineNumberPos].start_location[6] = reheat_buf[file_offset++];
						tablePtr[nLineNumberPos].start_location[7] = reheat_buf[file_offset++];
#endif
						tablePtr[nLineNumberPos].line_number[0] = 0;
						tablePtr[nLineNumberPos].line_number[1] = 0;
#ifdef USE_REHEAT_FILE
						fseek((FILE*)reheat_buf,file_offset,SEEK_SET);
						fread(&var, sizeof(var), 1, (FILE*)reheat_buf);
						tablePtr[nLineNumberPos].line_number[2] = var;
						file_offset++;

						fseek((FILE*)reheat_buf,file_offset,SEEK_SET);
						fread(&var, sizeof(var), 1, (FILE*)reheat_buf);
						tablePtr[nLineNumberPos].line_number[3]= var;
						file_offset++;
#else
						tablePtr[nLineNumberPos].line_number[2] = reheat_buf[file_offset++];
						tablePtr[nLineNumberPos].line_number[3] = reheat_buf[file_offset++];
#endif
					}
					break;
				}
			}

			break;
		}
	}

	*entryCountPtr = nLineNumbers;

	return JVMDI_ERROR_NONE;
}

int reheatGetLocalVariableTable(unsigned int clsHash, unsigned int methHash, unsigned int methSig, int *entryCountPtr, JVMDI_local_variable_entry *tablePtr, unsigned long* pDataLength)
{
	unsigned int nLocalVariableTableOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;
	unsigned int nLocalVariables = 0;
	unsigned int nMethodHash;
	unsigned int nMethodSig;

	int file_offset = 0;

	*pDataLength = 0;

	Read4(reheat_buf, &file_offset);
	nLocalVariableTableOffset = Read4(reheat_buf, &file_offset);

	if(nLocalVariableTableOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nLocalVariableTableOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nMethodsOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nMethodsOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			unsigned int nNumMethodIDs;
			unsigned int nMethodPos;

			file_offset = nMethodsOffset;
			nNumMethodIDs = Read4(reheat_buf, &file_offset);

			for(nMethodPos = 0; nMethodPos < nNumMethodIDs; ++nMethodPos)
			{
				//unsigned int nLocalVariableTableOffset;

				nMethodHash = Read4(reheat_buf, &file_offset);
				nMethodSig = Read4(reheat_buf, &file_offset);
				nLocalVariableTableOffset = Read4(reheat_buf, &file_offset);

				if((nMethodHash == methHash) && (nMethodSig == methSig))
				{
					unsigned int nLocalVariablePos;
					long int startPos;
					char* strTextOut;

					file_offset = nLocalVariableTableOffset;

					startPos = file_offset;
					nLocalVariables = Read2(reheat_buf, &file_offset);

					strTextOut = &((char*)tablePtr)[nLocalVariables*sizeof(JVMDI_local_variable_entry)];

					for(nLocalVariablePos = 0; nLocalVariablePos < nLocalVariables; ++nLocalVariablePos)
					{
						unsigned short start_pc = (unsigned short)Read2(reheat_buf, &file_offset);
    					unsigned short length = (unsigned short)Read2(reheat_buf, &file_offset);
    					unsigned short name_index = (unsigned short)Read2(reheat_buf, &file_offset);
    					unsigned short descriptor_index = (unsigned short)Read2(reheat_buf, &file_offset);
    					unsigned short idx = (unsigned short)Read2(reheat_buf, &file_offset);
						long int pos = file_offset;
						char * strText;
						unsigned long offset;

						tablePtr[nLocalVariablePos].start_location[0] = 0;
						tablePtr[nLocalVariablePos].start_location[1] = 0;
						tablePtr[nLocalVariablePos].start_location[2] = 0;
						tablePtr[nLocalVariablePos].start_location[3] = 0;
						tablePtr[nLocalVariablePos].start_location[4] = 0;
						tablePtr[nLocalVariablePos].start_location[5] = 0;
						tablePtr[nLocalVariablePos].start_location[6] = start_pc >> 8;
						tablePtr[nLocalVariablePos].start_location[7] = start_pc & 0xFF;
						tablePtr[nLocalVariablePos].length[0] = 0;
						tablePtr[nLocalVariablePos].length[1] = 0;
						tablePtr[nLocalVariablePos].length[2] = length >> 8;
						tablePtr[nLocalVariablePos].length[3] = length & 0xFF;

						file_offset = startPos+name_index;
						offset = (unsigned long)strTextOut - (unsigned long)tablePtr;
						tablePtr[nLocalVariablePos].name[0] = (unsigned char)((offset >> 24) & 0xFF);
						tablePtr[nLocalVariablePos].name[1] = (unsigned char)((offset >> 16) & 0xFF);
						tablePtr[nLocalVariablePos].name[2] = (unsigned char)((offset >> 8) & 0xFF);
						tablePtr[nLocalVariablePos].name[3] = (unsigned char)(offset & 0xFF);


		#ifdef USE_REHEAT_FILE
						strTextOut += 1 + fstrrcpy((char*)tablePtr + offset,(FILE *)reheat_buf,file_offset);
		#else
						strText = (char*)&reheat_buf[file_offset];
						strTextOut += 1+strlen(strText);
						strcpy((char*)tablePtr + offset, strText);
		#endif
						file_offset = startPos+descriptor_index;
						offset = (unsigned long)strTextOut - (unsigned long)tablePtr;
						tablePtr[nLocalVariablePos].signature[0] = (unsigned char)((offset >> 24) & 0xFF);
						tablePtr[nLocalVariablePos].signature[1] = (unsigned char)((offset >> 16) & 0xFF);
						tablePtr[nLocalVariablePos].signature[2] = (unsigned char)((offset >> 8) & 0xFF);
						tablePtr[nLocalVariablePos].signature[3] = (unsigned char)(offset & 0xFF);
		#ifdef USE_REHEAT_FILE
						strTextOut += 1 + fstrrcpy((char*)tablePtr + offset,(FILE*)reheat_buf,file_offset);
		#else
						strText = (char*)&reheat_buf[file_offset];
						strTextOut += 1+strlen(strText);
						strcpy((char*)tablePtr + offset, strText);
		#endif
						tablePtr[nLocalVariablePos].slot[0] = ((unsigned int)idx >> 24) & 0xFF;
						tablePtr[nLocalVariablePos].slot[1] = ((unsigned int)idx >> 16) & 0xFF;
						tablePtr[nLocalVariablePos].slot[2] = ((unsigned int)idx >> 8) & 0xFF;
						tablePtr[nLocalVariablePos].slot[3] = (unsigned int)idx & 0xFF;

						file_offset = pos;
					}

					*pDataLength = (unsigned long)strTextOut - (unsigned long)tablePtr;
				}
			}

			break;
		}
	}

	*entryCountPtr = nLocalVariables;

	return JVMDI_ERROR_NONE;
}

int reheatGetSourceFileName(unsigned int clsHash, char *sourceNamePtr)
{
	unsigned int nSourceFileNameOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nSourceFileNameOffset = Read4(reheat_buf, &file_offset);



	if(nSourceFileNameOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nSourceFileNameOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nFileNameOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nFileNameOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			file_offset = nFileNameOffset;

		#ifdef USE_REHEAT_FILE
			fstrrcpy(sourceNamePtr,(FILE*)reheat_buf,file_offset);
		#else
			strcpy(sourceNamePtr, (char*)&reheat_buf[file_offset]);
		#endif
			break;
		}
	}

	return JVMDI_ERROR_NONE;
}

int reheatGetClassSignature(unsigned int clsHash, char *sigPtr)
{
	unsigned int nClassNameOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	strcpy(sigPtr, "x");

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nClassNameOffset = Read4(reheat_buf, &file_offset);

	if(nClassNameOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nClassNameOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nNameOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nNameOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
            /*isha change*/

		{
			file_offset = nNameOffset;
		#ifdef USE_REHEAT_FILE
			fstrrcpy(sigPtr,(FILE*)reheat_buf,file_offset);
		#else
			strcpy(sigPtr, (char*)&reheat_buf[file_offset]);
		#endif
			break;
		}
	}

	return JVMDI_ERROR_NONE;
}

int reheatGetFieldName(unsigned int clsHash, unsigned int field, char *namePtr)
{
	unsigned int nFieldNameOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nFieldNameOffset = Read4(reheat_buf, &file_offset);

	if(nFieldNameOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nFieldNameOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nFieldsOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nFieldsOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			unsigned int nNumFieldIDs;
			unsigned int nFieldPos;

			file_offset = nFieldsOffset;
			nNumFieldIDs = Read4(reheat_buf, &file_offset);

			for(nFieldPos = 0; nFieldPos < nNumFieldIDs; ++nFieldPos)
			{
				unsigned int nFieldID;
				unsigned int nNameOffset;
				int nLen;
				int nPos;

				nFieldID = Read4(reheat_buf, &file_offset);
				nNameOffset = Read4(reheat_buf, &file_offset);

				if(nFieldID == field)
				{
					file_offset = nNameOffset;
					nPos = 0;

			#ifdef USE_REHEAT_FILE
						fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
			#else
						strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
			#endif
					nLen = 1 + strlen(&namePtr[nPos]);
					nPos += nLen;
					file_offset += nLen;
			#ifdef USE_REHEAT_FILE
						fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
			#else
						strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
			#endif
					nLen = 1 + strlen(&namePtr[nPos]);
					nPos += nLen;
					file_offset += nLen;
					break;
				}
				else if(nFieldID > field)
				{
					break;
				}
			}

			break;
		}
	}

	return JVMDI_ERROR_NONE;
}

int reheatGetMethodName(unsigned int clsHash, unsigned int methHash, unsigned int methSig, char *namePtr)
{
	unsigned int nMethodNameOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nMethodNameOffset = Read4(reheat_buf, &file_offset);

	if(nMethodNameOffset == 0xFFFFFFFF)
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nMethodNameOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nMethodsOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nMethodsOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			unsigned int nNumMethodIDs;
			unsigned int nMethodPos;

			file_offset = nMethodsOffset;
			nNumMethodIDs = Read4(reheat_buf, &file_offset);

			for(nMethodPos = 0; nMethodPos < nNumMethodIDs; ++nMethodPos)
			{
				unsigned int nMethodHash;
				unsigned int nMethodSig;
				unsigned int nNameOffset;
				int nLen;
				int nPos;

				nMethodHash = Read4(reheat_buf, &file_offset);
				nMethodSig = Read4(reheat_buf, &file_offset);
				nNameOffset = Read4(reheat_buf, &file_offset);

				if((methHash == nMethodHash) && (methSig == nMethodSig))
				{
					file_offset = nNameOffset;
					nPos = 0;
			#ifdef USE_REHEAT_FILE
						fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
			#else
						strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
			#endif

					nLen = 1 + strlen(&namePtr[nPos]);
					nPos += nLen;
					file_offset += nLen;

			#ifdef USE_REHEAT_FILE
					fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
			#else
					strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
			#endif
					nLen = 1 + strlen(&namePtr[nPos]);
					nPos += nLen;
					file_offset += nLen;
					break;
				}
			}

			break;
		}
	}

	return JVMDI_ERROR_NONE;
}

int reheatGetFieldNames(unsigned int clsHash, char *namePtr)
{
	unsigned int nFieldNameOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;
	int saved_file_offset = 0;
	int nPos = 0;

	namePtr[nPos++] = 0;
	namePtr[nPos++] = 0;
	namePtr[nPos++] = 0;
	namePtr[nPos++] = 0;

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nFieldNameOffset = Read4(reheat_buf, &file_offset);

	if(nFieldNameOffset == 0xFFFFFFFF)
	{
		return nPos;
	}

	file_offset = nFieldNameOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nFieldsOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nFieldsOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			unsigned int nNumFieldIDs;
			unsigned int nFieldPos;

			nPos = 0;

			file_offset = nFieldsOffset;
			nNumFieldIDs = Read4(reheat_buf, &file_offset);

			namePtr[nPos++] = (nNumFieldIDs >> 24) & 0xFF;
			namePtr[nPos++] = (nNumFieldIDs >> 16) & 0xFF;
			namePtr[nPos++] = (nNumFieldIDs >> 8) & 0xFF;
			namePtr[nPos++] = nNumFieldIDs & 0xFF;

			saved_file_offset = file_offset;

			for(nFieldPos = 0; nFieldPos < nNumFieldIDs; ++nFieldPos)
			{
				unsigned int nFieldID;
				unsigned int nNameOffset;
				int nLen;

				file_offset = saved_file_offset;

				nFieldID = Read4(reheat_buf, &file_offset);
				nNameOffset = Read4(reheat_buf, &file_offset);

				namePtr[nPos++] = (nFieldID >> 24) & 0xFF;
				namePtr[nPos++] = (nFieldID >> 16) & 0xFF;
				namePtr[nPos++] = (nFieldID >> 8) & 0xFF;
				namePtr[nPos++] = nFieldID & 0xFF;

				saved_file_offset = file_offset;

				file_offset = nNameOffset;

#ifdef USE_REHEAT_FILE
							fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
#else
							strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
#endif
				nLen = 1 + strlen(&namePtr[nPos]);
				nPos += nLen;
				file_offset += nLen;

#ifdef USE_REHEAT_FILE
							fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
#else
							strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
#endif
				nLen = 1 + strlen(&namePtr[nPos]);
				nPos += nLen;
				file_offset += nLen;
			}

			break;
		}
	}

	return nPos;
}

int reheatGetMethodNames(unsigned int clsHash, char *namePtr)
{
	unsigned int nMethodNameOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;
	unsigned int nClassID;
	unsigned int nMethodsOffset;

	int file_offset = 0;
	int saved_file_offset = 0;
	int nPos = 0;

	namePtr[nPos++] = 0;
	namePtr[nPos++] = 0;
	namePtr[nPos++] = 0;
	namePtr[nPos++] = 0;

	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nMethodNameOffset = Read4(reheat_buf, &file_offset);

	if(nMethodNameOffset == 0xFFFFFFFF)
	{
		return nPos;
	}

	file_offset = nMethodNameOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);


	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		nClassID = Read4(reheat_buf, &file_offset);
		nMethodsOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			unsigned int nNumMethodIDs;
			unsigned int nMethodPos;

			nPos = 0;

			file_offset = nMethodsOffset;
			nNumMethodIDs = Read4(reheat_buf, &file_offset);

			namePtr[nPos++] = (nNumMethodIDs >> 24) & 0xFF;
			namePtr[nPos++] = (nNumMethodIDs >> 16) & 0xFF;
			namePtr[nPos++] = (nNumMethodIDs >> 8) & 0xFF;
			namePtr[nPos++] = nNumMethodIDs & 0xFF;

			saved_file_offset = file_offset;

			for(nMethodPos = 0; nMethodPos < nNumMethodIDs; ++nMethodPos)
			{
				unsigned int methHash, methSig;
				unsigned int nNameOffset;
				int nLen;

				file_offset = saved_file_offset;

				methHash = Read4(reheat_buf, &file_offset);
				methSig = Read4(reheat_buf, &file_offset);
				nNameOffset = Read4(reheat_buf, &file_offset);

				namePtr[nPos++] = (methHash >> 24) & 0xFF;
				namePtr[nPos++] = (methHash >> 16) & 0xFF;
				namePtr[nPos++] = (methHash >> 8) & 0xFF;
				namePtr[nPos++] = methHash & 0xFF;
				namePtr[nPos++] = (methSig >> 24) & 0xFF;
				namePtr[nPos++] = (methSig >> 16) & 0xFF;
				namePtr[nPos++] = (methSig >> 8) & 0xFF;
				namePtr[nPos++] = methSig & 0xFF;

				saved_file_offset = file_offset;

				file_offset = nNameOffset;

#ifdef USE_REHEAT_FILE
							fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
#else
							strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
#endif
				nLen = 1 + strlen(&namePtr[nPos]);
				nPos += nLen;
				file_offset += nLen;

#ifdef USE_REHEAT_FILE
							fstrrcpy(&namePtr[nPos],(FILE*)reheat_buf,file_offset);
#else
							strcpy(&namePtr[nPos], &reheat_buf[file_offset]);
#endif
				nLen = 1 + strlen(&namePtr[nPos]);
				nPos += nLen;
				file_offset += nLen;
			}

			break;
		}
	}

	return nPos;
}

int reheatGetClassAccessFlags(unsigned int clsHash, unsigned short *access_flags)
{
	unsigned int nLineNumberTableOffset;
	unsigned int nAccessFlagOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	*access_flags = 0;

	nLineNumberTableOffset = Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nAccessFlagOffset = Read4(reheat_buf, &file_offset);

	if((nLineNumberTableOffset < 0x1C) || (nAccessFlagOffset == 0xFFFFFFFF))
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nAccessFlagOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nAccessFlags;

		nClassID = Read4(reheat_buf, &file_offset);
		nAccessFlags = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			*access_flags = (unsigned short)nAccessFlags;

			break;
		}
		else if(nClassID > clsHash)
		{
			break;
		}
	}

	return JVMDI_ERROR_NONE;
}

int reheatGetFieldAccessFlags(unsigned int clsHash, unsigned int field, unsigned short *access_flags)
{
	unsigned int nLineNumberTableOffset;
	unsigned int nAccessFlagOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	*access_flags = 0;

	nLineNumberTableOffset = Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nAccessFlagOffset = Read4(reheat_buf, &file_offset);

	if((nLineNumberTableOffset < 0x24) || (nAccessFlagOffset == 0xFFFFFFFF))
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nAccessFlagOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nFieldOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nFieldOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			int nFieldIDs;
			int nFieldPos;

			file_offset = nFieldOffset;
			nFieldIDs = Read4(reheat_buf, &file_offset);

			for(nFieldPos = 0; nFieldPos < nFieldIDs; ++nFieldPos)
			{
				unsigned int nFieldID;
				unsigned int nAccessFlags;

				nFieldID = Read4(reheat_buf, &file_offset);
				nAccessFlags = Read4(reheat_buf, &file_offset);

				if(nFieldID == field)
				{
					*access_flags = (unsigned short)nAccessFlags;
					break;
				}
				else if (nFieldID > field)
				{
					break;
				}
			}

			break;
		}
	}
	return JVMDI_ERROR_NONE;
}

int reheatGetMethodAccessFlags(unsigned int clsHash, unsigned int methHash, unsigned int methSig,unsigned short *access_flags)
{
	unsigned int nLineNumberTableOffset;
	unsigned int nAccessFlagOffset;
	unsigned int nNumClassIDs;
	unsigned int nClassPos;

	int file_offset = 0;

	*access_flags = 0;

	nLineNumberTableOffset = Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	Read4(reheat_buf, &file_offset);
	nAccessFlagOffset = Read4(reheat_buf, &file_offset);

	if((nLineNumberTableOffset < 0x24) || (nAccessFlagOffset == 0xFFFFFFFF))
	{
		return JVMDI_ERROR_NOT_IMPLEMENTED;
	}

	file_offset = nAccessFlagOffset;
	nNumClassIDs = Read4(reheat_buf, &file_offset);

	for(nClassPos = 0; nClassPos < nNumClassIDs; ++nClassPos)
	{
		unsigned int nClassID;
		unsigned int nMethodOffset;

		nClassID = Read4(reheat_buf, &file_offset);
		nMethodOffset = Read4(reheat_buf, &file_offset);

		if(nClassID == clsHash)
		{
			int nMethodIDs;
			int nMethodPos;

			file_offset = nMethodOffset;
			nMethodIDs = Read4(reheat_buf, &file_offset);

			for(nMethodPos = 0; nMethodPos < nMethodIDs; ++nMethodPos)
			{
				unsigned int nMethodHash;
				unsigned int nMethodSig;
				unsigned int nAccessFlags;

				nMethodHash = Read4(reheat_buf, &file_offset);
				nMethodSig = Read4(reheat_buf, &file_offset);
				nAccessFlags = Read4(reheat_buf, &file_offset);

				if((methHash == nMethodHash) && (methSig == nMethodSig))
				{
					*access_flags = (unsigned short)nAccessFlags;
					break;
				}
			}
			break;
		}
	}


	return JVMDI_ERROR_NONE;
}

#if defined(WIN32) ||defined (MHDK_STBS)
void SetRHEFIlePath(const char* str)
{
	strcpy(gRHEFilePath,str);
}
void LoadRHEFile()
{
	FILE* file_handle;
	int nCharPos = 0;
	int length;
	int pos = 0;
#ifdef USE_REHEAT_FILE
		if(reheat_buf)
		{
			
			fclose((FILE*)reheat_buf);
		}
#else
		if(reheat_buf)
		{
			free(reheat_buf);
		}
#endif

#ifdef USE_REHEAT_FILE
		/*(FILE *)*/reheat_buf = fopen(gRHEFilePath, "rb");
		if(reheat_buf != NULL)
		{
			fseek((FILE*)reheat_buf, 0, SEEK_SET);
		}
#else
		file_handle = fopen(gRHEFilePath, "rb");
		if(file_handle != NULL)
		{
			fseek(file_handle, 0, SEEK_END);
			length = ftell(file_handle);
			fseek(file_handle, 0, SEEK_SET);

			reheat_buf = (unsigned char*)malloc(length);

			fread(reheat_buf, length, 1, file_handle);
			fclose(file_handle);

			if(Read4(reheat_buf, &pos) < 0x1C)
			{
				fprintf(stderr, "Old ReHeat file format detected (will probably work, but should rebuild)\n");
				EPGE_DBG(("SA: NewApplication Old ReHeat file format detected (will probably work, but should rebuild) \n"));
			}
		}
#endif
	else
	{
		EPGE_DBG(("SA: LoadRHEFile ReHeat Not found!!!\n"));
	
	}
}
#endif
#endif
