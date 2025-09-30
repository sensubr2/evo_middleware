#pragma once

typedef struct _xtvfsStatusObject xtvfsStatusObject;


namespace xArchiver {
	typedef int tFileHandle;

	class XTVFSAdapter {
	public:
		static bool changeDirectory(char* dir);
		static bool getContentFilename(char** contentFilename);
		static bool getNextMetadataFilename(char** metadataFilename);
		static bool openFile(char* filename, tFileHandle* handle);
		static bool openCreateFile(char* filename, tFileHandle* handle);
		static bool closeFile(tFileHandle handle);
		static int  XTVFSAdapter_FileEnum(char* path, xtvfsStatusObject *pstat);

		static bool isContentFile(const char* filename);

		static const int MAX_PATH_LENGTH = 200;
		static const int MAX_DIRECTORY_FILES = 9;
		static const char PATH_DELIMITER = '\\';
	private:
		XTVFSAdapter() {}
		XTVFSAdapter(XTVFSAdapter&) {}
		static void init();
	private:
		static char filenames_[MAX_DIRECTORY_FILES][MAX_PATH_LENGTH];
		static unsigned int counter_;
		static unsigned int iterCounter_;
		static bool isErrorOccur_;
	};
	
}
