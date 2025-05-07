/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#include <mde/system/file_system.h>

namespace MDE
{
	class SubsetFileSystem: public FileSystem
	{
		String path;
		FileSystem* parentFs;
	public:
		SubsetFileSystem(FileSystem* parentFs, String path)
		{
			this->parentFs = parentFs;
			this->path = path;
		}
		virtual InputStream* createInputStream(String fileName)
		{
			try
			{
				return parentFs->createInputStream(path + fileName);
			}
			catch (Exception&)
			{
				
			}
			return parentFs->createInputStream(path + "/" + fileName);
		}

		virtual OutputStream* createOutputStream(String fileName)
		{
			try
			{
				return parentFs->createOutputStream(path + fileName);
			}
			catch (Exception&) {}
			return parentFs->createOutputStream(path + "/" + fileName);
		}

		virtual String getClassName()
		{
			return "SubsetFileSystem";
		}
	};

	FileSystem* FileSystem::createSubsetFileSystem(String path)
	{
		return new SubsetFileSystem(this, path);
	}
}
