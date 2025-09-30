#pragma once

namespace xArchiver {

	typedef void* tXCatalogHandle;
	typedef unsigned short tXProgramHandle;
	const int MAX_TITLE_LENGTH = 41;

	struct UploadDetails {
		unsigned long clientId;
		unsigned long nominalTime;
		unsigned short serviceKey;
		unsigned short startGuardTime;
		unsigned short endGuardTime;
		unsigned char title[MAX_TITLE_LENGTH];
	};

	enum EpgMessageCode {
		E_START_UPLOAD = 30,
		E_START_DOWNLOAD = 31,
		E_FINISH_UPLOAD = 32,
		E_FINISH_DOWNLOAD = 33,
		E_CANCEL_UPLOAD = 34,
		E_CANCEL_DOWNLOAD = 35,
		E_PROGRESS_UPDATE = 40
	};

	enum PscEntryStatus {
		E_NO_ARCHIVE = 0, 
		E_DOWNLOADING = 20,
		E_UPLOADING = 21,
		E_ARCH_REMOTE = 22,
		E_ARCH_LOCAL = 23
	};


	class PscAdapter {
	public:
		static bool notifyReady();
		static bool getUploadDetails(tXCatalogHandle hCat, tXProgramHandle hProg,
			UploadDetails& details);

		static bool setArchiveStatus(tXCatalogHandle hCat, tXProgramHandle hProg, 
			unsigned short status, unsigned short msgCode);

		static bool getArchiveStatus(tXCatalogHandle hCat, tXProgramHandle hProg, 
			unsigned short* status);

		static bool getDirectory(tXCatalogHandle hCat, tXProgramHandle hProg,
			unsigned char* dir);

		static bool setOpCode(tXCatalogHandle hCat, tXProgramHandle hProg,
			unsigned short opCode);

		static bool getOpCode(tXCatalogHandle hCat, tXProgramHandle hProg,
			unsigned short* opCode);

		static bool setProgress(tXCatalogHandle hCat, tXProgramHandle hProg,
			unsigned short percent);

		static bool getFileSize(tXCatalogHandle hCat, tXProgramHandle hProg,
			unsigned long* fsize);

	private:
		PscAdapter() {}
		PscAdapter(PscAdapter&) {}
		static const int XARC_STATUS_PROP;
		static const int XARC_OPCODE_PROP;

		static bool notifyApp(unsigned short msgCode);
	};

}

