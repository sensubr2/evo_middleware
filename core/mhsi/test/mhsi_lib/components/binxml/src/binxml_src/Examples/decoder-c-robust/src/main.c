#ifdef WIN32
	#include <windows.h>
#else
	#include <sys/types.h>
	#include <sys/stat.h>
	#include <sys/param.h>
#endif	
#include <stdio.h>
#include <stdlib.h>


#include "EwUtil.h"
#include "EwTextualWrapper.h"
#include "EwPrimitives.h"  /* redefines 'bool' in strict C */
#include "EwCustomisationManager.h"  /* redefines 'bool' in strict C */
#include "EwContainerDecoderInterface.h"
#include "EwDecoderInterface.h"
#include "EwDecoderCodec.h"
#include "FullTestCodec.h"


#define IN_EXT		                ".bix"
#define OUT_EXT		                ".xml"
#define ERR_USAGE                   -1
#define ERR_REGISTRATION            -2
#define ERR_FILENOTFOUND            -3

unsigned int iInExtSize;
unsigned int iOutExtSize;
EwBool bPrettyPrint = false;   

/* functions */
int decodeAndCreateFile(EwDecoderHandler hDecoder, EwDecoderPayloadListener* pPayloadListener,
                        char* szInputFilePath, char* szOutputFilePath);
void decodeFilesInDir(EwDecoderHandler decoderHandler, const char* szInputPath, const char* szOutputPath);

/** This example decodes all encoded BIX files from a directory.
 * It goes through the directory and its subdirectories recursively, 
 * looks for the files with extension IN_EXT and decodes them.
 * It creates the same directory tree in the output directory, and writes the decoded files 
 * to it under the same name but with extension OUT_EXT.\n
 * If output directory and input directory are the same one, decoded files will 
 * be created along encoded files.
 *
 * The example consists in 5 steps:
 *		1. Register license key (optional).
 *			If and only if you are using an evaluation, you should register the license key to unlock library.
 *          Otherwise, this registering is useless and will be successful whatever the provided key.
 *		2. Initialize decoding process : load precompiled schema and the decoderinit.
 *		3. Create decoder.
 *			Use function EwDecoderCreate() to create a decoder instance.
 *		4. Parse directory's files.
 *			Search the encoded BIX files, and for each found file (in function decodeFilesInDir()):
 *			4.1 Set Container.
 *				Open the file, load data from it, and attach it to decoder.
 *			4.2 Set Payload Listener.
 *				Create file for decoded XML file, and init XMLWriter with it.
 *		5. Release.
 *			Destroy the decoder with EwDecoderRelease().
 *
 * You can execute this 'decoder' with the encoded example file:
 *
 *			baseDecoderDirectoryToXML ../../data/schema.pbd ../../data/decoderinit formatPrettyPrint ../../data/encoded ../../data/decoded
 */
int main(int argc,char **argv) {
	EwInt iSize=0, iInitBufferSize = 0;
	char* szPrecompiledSchema;
	char* szDecoderInit;
	char* szInputDir;
	char* szOutputDir;
	unsigned char* pPrecompiledSchemaBuffer;
	unsigned char* pDecoderInitBuffer;
	EwDecoderHandler hDecoder;

	iInExtSize = strlen(IN_EXT);
	iOutExtSize = strlen(OUT_EXT);

	if (argc < 5){
		printf("Usage : baseDecoderDirectoryToXML <precompiled schema> <decoderinit> <formatPrettyPrint/formatSingleLine> <directory to decode> [<decoded directory>]\n");
		printf(" <precompiled schema>	- filepath to precompiled schema file.\n");
		printf(" <decoderinit>	        - filepath to decoderInit file.\n");
		printf(" <formatPrettyPrint/formatSingleLine> - XML writing format.\n");
		printf("					formatPrettyPrint - human-readable form.\n");
		printf("					formatSingleLine  - XML in a single line.\n");
		printf(" <directory to decode>	- name of the directory to decode.\n");
		printf(" <decoded directory>	- name of the decoded file(optional).\n");
		return ERR_USAGE;
	};
	
	szPrecompiledSchema = argv[1];
	szDecoderInit = argv[2];

	if (streql("formatPrettyPrint",argv[3]))
		bPrettyPrint = 1;
	else
		bPrettyPrint = 0;

	szInputDir = argv[4];

	if (argc > 5)
		szOutputDir = argv[5];
	else
		szOutputDir = szInputDir;


			/**************** STEP 2. Initialize decoding process. ****/

	pPrecompiledSchemaBuffer = openAndLoadFileInBuffer(szPrecompiledSchema,&iSize);
	if (iSize == 0){
		printf("File <%s> of Compiled Schema is not found\n",szPrecompiledSchema);
		exit(1);
	}

	pDecoderInitBuffer = openAndLoadFileInBuffer(szDecoderInit,&iInitBufferSize);
	if (iInitBufferSize == 0){
		printf("decoderinit file <%s> not found\n",szDecoderInit);
		exit(1);
	}

			/**************** STEP 3. Create decoder. ************/
	createDir(szOutputDir);

	hDecoder = EwDecoderCreate(pPrecompiledSchemaBuffer, iSize, pDecoderInitBuffer, iInitBufferSize, &XMLWriter);//pPayloadListener);


	EwDecoderRegisterCodec(hDecoder, &FullTestCodec);

			/**************** STEP 4. Parse directory's files, decode and output. *********************/

	decodeFilesInDir(hDecoder, szInputDir, szOutputDir);


			/**************** STEP 5. RELEASE. *******************/
	EwDecoderRelease(hDecoder);


	if (pPrecompiledSchemaBuffer) 
		free(pPrecompiledSchemaBuffer);
	if (pDecoderInitBuffer) 
		free(pDecoderInitBuffer);

	return 0;
}




/**
 * Decodes a single file
 */

int decodeAndCreateFile(EwDecoderHandler hDecoder, EwDecoderPayloadListener* pPayloadListener,
                        char* szInputFilePath, char* szOutputFilePath) {
	
    unsigned char* buffer = NULL;           // input from file 
	FILE* fileOutput = NULL;

	EwU32 fid=0;
	EwInt iNbFUs;
	EwByte **pFUs;
	EwInt iFUSize;
	int i;

    // Load Container 
    EwInt iSize=0;
    buffer = openAndLoadFileInBuffer(szInputFilePath,&iSize);


    if (iSize != 0) {
        // Attach Payload listener to decoder 
		fileOutput = fopen(szOutputFilePath,"wt");
		if (fileOutput) {
		    XMLWriterInit(fileOutput, bPrettyPrint);

			printf("processing %s\n", szInputFilePath);
		    EwDecoderSetPayloadListener(hDecoder, pPayloadListener);

			EwDecoderDecodeContainer(hDecoder, buffer);

			iNbFUs = EwDecoderGetNbFUs(hDecoder);
			if(iNbFUs!=1){
				printf("Invalid number of Fragment Unit. It should be 1!\n");
				exit(-1);
			}
			pFUs = EwDecoderGetFUs(hDecoder);

			iFUSize = EwDecoderGetFULength(hDecoder, i);
		
			if(EwDecoderDecodeFU(hDecoder, pFUs[0], iFUSize, NULL, 0) != EW_OK){
				printf("Error decoding \"%s\"\n", szInputFilePath);
				exit(-1);
			}
			else{
				while(EwDecoderGetStatus(hDecoder)!=EW_NO_DATA){
					EwDecoderContinue(hDecoder);
				}
			}

			free(pFUs);

            // release 
            XMLWriterRelease();
            free(buffer);
			fclose(fileOutput);
		}
        else {
			printf("Cannot create file %s\n",szOutputFilePath);
            return ERR_FILENOTFOUND;
        }
    }
    else {
	    printf("File %s not found\n",szInputFilePath);
        return ERR_FILENOTFOUND;
    }

    return 0;
}



/**
 * Recursive decoding in file directories
 */
void decodeFilesInDir(EwDecoderHandler decoderHandler, const char* szInputPath, const char* szOutputPath){
	EwInt iSize=0;
	EwBool bFound, bDir;
	char* szFileName;
	char* szOutputDirPath;
	char* szNextDirPath;
	char* szOutputFilePath;
	char* szInputFilePath;
	FILE* isFile;
	char* mystr;
	char* szFilePath;
#ifdef WIN32
	WIN32_FIND_DATA FindFileData;
	HANDLE hFind;
#else
	DIR* dir;
	DIR* tempDir;
	struct dirent* entry;
	int retval;
#endif
	char* szSearch = (char*)malloc(strlen(szInputPath) + 3);	
	sprintf(szSearch, "%s/*", szInputPath); 

#ifdef WIN32
	hFind = FindFirstFile(szSearch, &FindFileData);
	if (hFind == INVALID_HANDLE_VALUE) {
#else
	dir = opendir(szInputPath);
	if (dir == NULL) {
#endif
		return;
	}
	else{/* continue search */
#ifdef WIN32
#else
	entry = readdir(dir);
	if (entry == NULL) 
		return;
#endif
		do{
			bFound = false;
			bDir = false;
#ifdef WIN32
			szFileName = FindFileData.cFileName;
#else
			szFileName = entry->d_name;
#endif
			szFilePath = (char*)malloc(strlen(szFileName) + 1 + strlen(szInputPath) + 1);
			sprintf(szFilePath, "%s/%s", szInputPath, szFileName);
#ifdef WIN32
			isFile = fopen(szFilePath, "r");
			if (isFile)
				fclose(isFile);
#else
			tempDir = opendir(szFilePath);
			if (tempDir){
				closedir(tempDir);
				isFile = 0;
			}
			else
				isFile = (FILE*)1;
#endif
			free(szFilePath);

			if (!isFile && 
				strcmp(szFileName, ".") != 0 &&
				strcmp(szFileName, "..") != 0){
				bDir = true;
				bFound = true;
			}
			else{
				mystr = (char*)malloc(iInExtSize + 1);
				if (strlen(szFileName) > iInExtSize && 
						strcmp(strlwrascii(mystr, szFileName + strlen(szFileName) - iInExtSize), IN_EXT) == 0){
					bFound = true;
				}
				free(mystr);
			}
			if (bFound){
				if (bDir){/* decode a directory*/
					/* create output dir */
					szOutputDirPath = (char*)malloc(strlen(szOutputPath) + 1 + strlen(szFileName) + 1);
					sprintf(szOutputDirPath, "%s/%s", szOutputPath, szFileName);

					createDir(szOutputDirPath);
					/* decode child directory*/
					szNextDirPath = (char*)malloc(strlen(szInputPath) + 1 + strlen(szFileName) + 1);
					sprintf(szNextDirPath, "%s/%s", szInputPath, szFileName);
					
					decodeFilesInDir(decoderHandler, szNextDirPath, szOutputDirPath);
					free(szOutputDirPath);
					free(szNextDirPath);
				}
				else{
                    /* create file name to be decoded */
                    szInputFilePath = (char*)malloc(strlen(szInputPath) + 1 + strlen(szFileName) + 1);
                    sprintf(szInputFilePath, "%s/%s", szInputPath, szFileName);
	                /* create file name for decoded XML */
                    szOutputFilePath = (char*)malloc(strlen(szOutputPath) + 1 + strlen(szFileName) + 1 + iOutExtSize + 1);
                    sprintf(szOutputFilePath, "%s/%s", szOutputPath, szFileName);
                    strcpy(szOutputFilePath + strlen(szOutputFilePath) - iInExtSize, OUT_EXT);
                    
                    /****************************************/
                    decodeAndCreateFile(decoderHandler , &XMLWriter, 
                                        szInputFilePath, szOutputFilePath);
                    /****************************************/

                    free(szInputFilePath);
                    free(szOutputFilePath);
				}
			}
#ifdef WIN32
		}while(FindNextFile(hFind, &FindFileData));
	FindClose(hFind);
#else
		entry = readdir(dir);
		}while(entry != NULL);
	closedir(dir);
#endif
	}
	free(szSearch);
}







