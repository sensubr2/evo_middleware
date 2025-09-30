#include <stdafx.h>

using namespace xArchiver;

/*
	ReadFile - Reads input file, opens file if necessary (if fileHandler=-2)

	fileName : The file to read
	buffer   : The buffer to read the data to (buffer must be initialized to min value of bytesToRead)
	bytesToRead : The number of bytes to read
	Returns     : Number of bytes actually read.
	Note: fileHandler param with the value of -2 specifies - open file
*/
int FileUtility::ReadFile(const char* fileName,char *buffer,int bytesToRead,tFileHandle &fileHandler)
{
	int fh,bytesread;

	//Open file
	if(fileHandler==-2)
	{
		o_printf("Trying to open file (%s)\n",fileName);
		fh = _open(fileName, O_BINARY ); // C4996
		fileHandler = fh;
		if(fileHandler<0)
			o_printf("Failed to open file (%s)!\n",fileName);
		else
			o_printf("File ready for reading\n");

	}
	else
		fh=fileHandler;

	if( fh < 0 )
	{
		o_printf("file handler not initialized error!\n");
		return 0;
	}
	
	//read data from file
	bytesread = _read( fh, buffer, bytesToRead );
	
	o_printf_debug("Read %d bytes from file\n",bytesread);

	//if bytesread =0 reached eof - thus close file.
	if(bytesread==0)
	{
		o_printf("Closing file (%s)\n",fileName);
		_close( fh );
	}

	return bytesread;
}


//Close file function (devied to win & stb)
bool FileUtility::CloseFile(int fileHandle)
{
#ifdef _WIN32
	int result = _close(fileHandle );
	if(result>=0)
		return true;
	else
		return false;
#else
	return XTVFSAdapter::closeFile(fileHandle);
#endif
}

//Open file function
bool FileUtility::OpenFile(const char *fileName,tFileHandle &fileHandle)
{
//#ifdef _WIN32
	fileHandle = _open(fileName, O_BINARY );

	if(fileHandle>=0)
		return true;
	else
		return false;
/*
#else
	char * tempFileName = new char[strlen(fileName)];

	memcpy(tempFileName,fileName,strlen(fileName));
	o_printf("Temp file name: %s\n",tempFileName);
	if(!XTVFSAdapter::openCreateFile(tempFileName,&fileHandle))
	{
		o_printf("Could not open file.\n", fileName);
		return false;
	}

	delete tempFileName;

	return true;
#endif
*/
}

//Write data to file
//Buff - buffer to write;
//bytesToWrite - number of bytes to write from buffer (doesn't has to be all the buffer)

int FileUtility::WriteFile(const char* fileName,char *buff,int bytesToWrite,tFileHandle &fileHandler)
{
	tFileHandle fh;
	int bytesWrote;

	//if bytes to write = 0 close file	
	if(bytesToWrite ==0 && fileHandler>0)
	{
#ifdef _WIN32
		_close(fileHandler);
#else
		XTVFSAdapter::closeFile((tFileHandle &)fileHandler);
#endif
		o_printf("Closed file\n");
		return 0;
	}


	if(fileHandler==-2 && bytesToWrite>0)
	{
		o_printf("Opening file for writing...\n", fileName);
#ifdef _WIN32
		fh = _open(fileName,O_WRONLY | O_BINARY | O_CREAT | O_TRUNC,0666); // C4996
#else
		
		//fh = _open(fileName, O_APPEND| O_CREAT | O_TRUNC);

		//FileHandle tfh;
		char * tempFileName = new char[strlen(fileName)];
		memcpy(tempFileName,fileName,strlen(fileName));
		o_printf("Temp file name: %s\n",tempFileName);
		if(!XTVFSAdapter::openCreateFile(tempFileName,&fh))
		{
			o_printf("Could not open file.\n", fileName);
			return 0;
		}

		delete tempFileName;
#endif
		fileHandler = fh;
		if(fileHandler>=0)
			o_printf("Opened file %s with %d file handle\n", fileName,fileHandler);
	}
	else
		fh=fileHandler;

	if( fh == -1 )
	{
		o_printf("Could not open file.\n", fileName);
		return 0;
	}

	bytesWrote = _write(fh, buff, bytesToWrite );
	
	o_printf_debug("Wrote %d bytes to file %s\n",bytesWrote,fileName);

	if(bytesWrote==0)
	{
#ifdef _WIN32
		_close( fh );
#else
		XTVFSAdapter::closeFile((tFileHandle &)fileHandler);
#endif
		o_printf("Closed file\n");
	}

	return bytesWrote;
}
/*File size for an already opened file
unsigned long FileUtility::FileSize(tFileHandle fh)
{	
	if(fh<0)
		return 0;

	_lseek (fh,0,SEEK_END);

	unsigned long size = _tell(fh);

	return size;
}*/


unsigned long FileUtility::FileSize(const char * fileName)
{
	//FILE * pFile;
	int fh = _open (fileName,O_BINARY);
	if(fh<0)
		return 0;

	_lseek (fh,0,SEEK_END);

	unsigned long size = _tell(fh);
	_close (fh);

	return size;
}

#ifndef _MSC_VER
void xArchiver::_itoa(int value,char * retVal)
{
	int temp = value;
	int orgLen = strlen(retVal);
	char * tempBuff = new char[orgLen];
	int len=0;
	do
	{
		int num = temp % 10;
		tempBuff[len] = (char)(num + 48);
		temp = temp / 10;
		len ++;

	}while(temp>0);
	for(int i=len-1;i>=0;i--)
		retVal[len-1-i]=tempBuff[i];
	retVal[len]='\0';
	delete tempBuff;
}
#endif
