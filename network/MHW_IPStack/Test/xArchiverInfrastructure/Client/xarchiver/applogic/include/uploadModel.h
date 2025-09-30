#pragma once

#include <messaging.h>

namespace xArchiver {

	class UploadModel;
	class TFTPAdapter;
	class TransferMonitor;

	class CompletionListener {
	public:
		virtual void notify(UploadModel* source) = 0;
		virtual ~CompletionListener() {}
	};

	enum ModelOperation {
		OP_UPLOAD,
		OP_DOWNLOAD,
		OP_LOCAL_DELETE,
		OP_CANCEL
	};

	class UploadModel {
	public:
		static const int MAX_PATH_LENGTH = 200;
		static const int MAX_CONTENT_ID_LENGTH = 32;

		UploadModel();

		void startChunkUpload(Message& msg);
		void startChunkDownload(Message& msg);

		void startMetadataUpload(Message& msg);
		void startMetadataDownload(Message& msg);

		void setUploadCompletionListener(CompletionListener*);
		void setDownloadCompletionListener(CompletionListener*);

		void setSessionID(tSessionID sid);
		tSessionID getSessionID();

		bool setLocalFolder(const unsigned char* folder);
		const unsigned char* getLocalFolder();

		void setOperation(ModelOperation op);

		void setActiveEntry(unsigned long catalogHanddle, unsigned short programHandle);

		void setPSCStatus(unsigned short status);

		static unsigned long getClientID();
		static void getContentID(unsigned short serviceKey, 
								 unsigned long nominalTime,
								 unsigned char* buff);

	private:
		CompletionListener* uploadCompListener_;
		CompletionListener* downloadCompListener_;
		tSessionID sid_;
		//unsigned char serverFolder_[MAX_PATH_LENGTH+1];
		unsigned char localFolder_[MAX_PATH_LENGTH+1];
		ModelOperation op_;
		unsigned long activeCatalogHandle_;
		unsigned short activeProgramHandle_;

		bool uploadFile(
			const char* fileName, 
			const char* serverPath, 
			const char* serverAddr, 
			unsigned short serverPort);

		bool downloadFile(
			const char* fileName, 
			const char* serverPath, 
			const char* serverAddr, 
			unsigned short serverPort,
			TransferMonitor* mon);

	};

};
