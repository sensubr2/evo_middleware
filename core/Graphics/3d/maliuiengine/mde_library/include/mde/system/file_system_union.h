#ifndef __ARM_MDE_FILE_SYSTEM_UNION_H__
#define __ARM_MDE_FILE_SYSTEM_UNION_H__

#include <mde/templates/array.h>
#include <mde/system/file_system.h>

namespace MDE
{
	/**
		Utility class for representing unions of file systems as a virtual file system.
		This class contains a collection of other file systems and represents them as a union.
		The root of each file system you add to the union is merged, allowing you to access all files
		within them at the same time. This is particulary useful when you are loading assets
		from i.e. MBA files which depends on other files. Create a FileSystem interface for each
		folder which contains data your MBA file might depend on, and then create a union of them
		and submit to a proxy. Using a FileSystemUnion when creating a proxy makes it easy to extend 
		the search paths of the proxy without modifying the proxy itself. When creating input and
		output streams, this class will try to open or create the file in one of the added file systems 
		at a time, starting with the one which was added first. The first successfull input/ouput stream
		is returned. If none of the added file systems are able to open the file, an exception is
		thrown.
	*/
	class FileSystemUnion: public FileSystem
	{
		/**
			Private array of file sytems which are united.
		*/
		Array<FileSystem*> paths;

	public:
		/**
			Adds a file system to the union.
			@param fs The file system to add to the union.
		*/
		void addFileSystem(FileSystem* fs);

		/**
			Removes a file system from the union.
			@param fs The file system to remove from the union.
		*/
		void removeFileSystem(FileSystem* fs);
		
		/* Inherited from FileSystem */
		virtual InputStream* createInputStream(String fileName);

		/* Inherited from FileSystem */
		virtual OutputStream* createOutputStream(String fileName);

		/* Inherited from Object*/
		virtual String getClassName();
	};
}

#endif

