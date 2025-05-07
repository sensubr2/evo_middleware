/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include <mde/system/file_system_union.h>

namespace MDE
{
	void FileSystemUnion::addFileSystem(FileSystem* fs)
	{
		if (paths.indexOf(fs) == -1) paths.add(fs);
	}

	void FileSystemUnion::removeFileSystem(FileSystem* fs)
	{
		paths.remove(fs);
	}

	InputStream* FileSystemUnion::createInputStream(String fileName)
	{
		for (unsigned int i = 0; i < paths.getSize(); i++)
		{
			try
			{
				InputStream* is = paths[i]->createInputStream(fileName);
				if (is) return is;
			}
			catch (Exception&)
			{
			}
		}
		throw Exception(String("File not found: ") + fileName);
	}

	OutputStream* FileSystemUnion::createOutputStream(String fileName)
	{
		for (unsigned int i = 0; i < paths.getSize(); i++)
		{
			try
			{
				OutputStream* os = paths[i]->createOutputStream(fileName);
				if (os) return os;
			}
			catch (Exception&)
			{
			}
		}
		throw Exception(String("Unable to create output stream: ") + fileName);
	}

	String FileSystemUnion::getClassName()
	{
		return "FileSystemUnion";
	}
}
