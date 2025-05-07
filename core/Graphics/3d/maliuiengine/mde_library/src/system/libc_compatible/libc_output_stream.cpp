/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "libc_output_stream.h"

#include <mde/platform.h>

namespace MDEImpl
{
	LIBCOutputStream::LIBCOutputStream(MDE::String fileName)
	{
#ifdef BRB_USE_POSIX_FILE_OP
		file = open(fileName.getCharString(), O_RDWR);
if (file == -1) MDE_IO_ERROR( (MDE::String("unable to write file: ")+fileName) );
#else
		file = fopen(fileName.getCharString(), "wb");
		if(file == NULL) MDE_IO_ERROR( (MDE::String("unable to write file: ")+fileName) );
#endif /* BRB_USE_POSIX_FILE_OP */
	}

	LIBCOutputStream::~LIBCOutputStream()
	{
#ifdef BRB_USE_POSIX_FILE_OP
		if(file!=-1) close(file);
#else
		if(file) fclose(file);
#endif /* BRB_USE_POSIX_FILE_OP */
		
	}

	void LIBCOutputStream::write_libc(void* src, unsigned int size1, unsigned int size2)
	{
#ifdef BRB_USE_POSIX_FILE_OP
		
		write (file, src, size2);
#else
		fwrite(src, size1, size2, file);
#endif /* BRB_USE_POSIX_FILE_OP */
	}

	void LIBCOutputStream::flush()
	{
#ifdef BRB_USE_POSIX_FILE_OP
#else
		fflush(file);
#endif /* BRB_USE_POSIX_FILE_OP */
	}

	MDE::String LIBCOutputStream::getClassName()
	{
		return "OutputStream (LIBCOutputStream)";
	}
}
