/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "libc_input_stream.h"
#include <errno.h>
#include <mde/platform.h>

#define MALI_ENGINE_DBG(__XXX__) 
//printf __XXX__




namespace MDEImpl
{
	LIBCInputStream::LIBCInputStream(MDE::String fileName)
	{

		MALI_ENGINE_DBG(("BRB: LIBCInputStream fopen <%s> \n", fileName.getCharString()));

#ifdef BRB_USE_POSIX_FILE_OP
		file = open(fileName.getCharString(), O_RDWR); //open--read and write
		if (file == -1)
#else
		file = fopen(fileName.getCharString(), "rb");
		if (file==NULL)
#endif /* BRB_USE_POSIX_FILE_OP */
		{
			MALI_ENGINE_DBG(("BRB: LIBCInputStream fopen <%s> Failed \n", fileName.getCharString()));

			MDE_FILE_NOT_FOUND(fileName);
		}
		else
		{
				MALI_ENGINE_DBG(("FILE Length [%d] \n", getLength()));
			MALI_ENGINE_DBG(("BRB: LIBCInputStream fopen <%s> file[0x%x] Success \n", fileName.getCharString(), file));

		}
	}

	LIBCInputStream::~LIBCInputStream()
	{
		MALI_ENGINE_DBG(("BRB: LIBCInputStream fclose file[0x%x]\n", file));
#ifdef BRB_USE_POSIX_FILE_OP
		if(file!=-1) close(file);
#else
		if(file) fclose(file);
#endif /* BRB_USE_POSIX_FILE_OP */
	}

	unsigned int LIBCInputStream::read_libc(void* dst, unsigned int size1, unsigned int size2)
	{
		//printf("FILE Length [%d] \n", getLength());


		//printf("BRB: LIBCInputStream fread dst<0x%x> size1[%d] size2[%d] file[0x%x] errno[%d] \n", dst, size1, size2, file, errno);
#ifdef BRB_USE_POSIX_FILE_OP
		unsigned int n = static_cast<unsigned int>( read(file, dst, size2*size1));
#else
		unsigned int n = static_cast<unsigned int>(fread(dst, size1, size2, file));

#endif /* BRB_USE_POSIX_FILE_OP */
		//printf("BRB: readcnt[%d] errno[%d] \n", n, errno);
		return n;
	}

	unsigned int LIBCInputStream::getLength()
	{
#ifdef BRB_USE_POSIX_FILE_OP

		unsigned int currentPos = lseek(file, 0, SEEK_CUR);

		unsigned int length = lseek (file, 0, SEEK_END);

		lseek (file, currentPos, SEEK_SET);
		return length;
#else
		unsigned int currentPos = ftell(file);
		fseek(file, 0, SEEK_END);
		unsigned int length = ftell(file);

		//reset the file pointer
		fseek(file, 0, currentPos);

		return length;
#endif /* BRB_USE_POSIX_FILE_OP */
	}

	unsigned int LIBCInputStream::getPosition()
	{
#ifdef BRB_USE_POSIX_FILE_OP
		return lseek(file, 0, SEEK_CUR);
#else
		return ftell(file);
#endif /* BRB_USE_POSIX_FILE_OP */
	}

	void LIBCInputStream::setPosition(unsigned int position)
	{
		MALI_ENGINE_DBG(("BRB: LIBCInputStream setPosition fseek position[%d] file[0x%x] \n", position, file));
#ifdef BRB_USE_POSIX_FILE_OP
		lseek (file, position, SEEK_SET);
#else
		fseek(file, position, SEEK_SET);
#endif /* BRB_USE_POSIX_FILE_OP */
	}

	MDE::String LIBCInputStream::getClassName()
	{
		return "InputStream (LIBCInputStream)";
	}
}
