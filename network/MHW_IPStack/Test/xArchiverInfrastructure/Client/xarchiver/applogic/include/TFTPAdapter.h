#pragma once

namespace xArchiver {

	class TFTPProgressListener {
	public:
		virtual void notify(unsigned long byteCount) = 0;
		virtual ~TFTPProgressListener() {}
	};

	// public for test purposes
	extern "C" void TFTPcallback(unsigned long bytes_sent, char* user_data);

	class TFTPAdapter {
	public:
		TFTPAdapter(const char* serverAddress, int serverPort);
		bool sendfile(const char* filename, const char* targetdir);
		bool recvfile(const char* filename, const char* sourcepath);
		inline int getSocket();
		void getTargetFilename(const char* filename, const char* targetdir, char* targetFilename);
		void setProgressListener(TFTPProgressListener* listener);

		~TFTPAdapter();
	private:
		TFTPAdapter(TFTPAdapter&) {}

		static int socket_;
		int tftpPort_;
		char tftpAddr_[20];
		TFTPProgressListener* listener_;
	};

	inline int TFTPAdapter::getSocket() {
		return socket_;
	}
}
