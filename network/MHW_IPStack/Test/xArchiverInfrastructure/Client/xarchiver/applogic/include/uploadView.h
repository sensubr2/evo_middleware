#pragma once

#include <messaging.h>
#include "uploadModel.h"


namespace xArchiver {

	class UploadView {
	public:
		UploadView(UploadModel* model, Connection* pCon);
		~UploadView();

		void sendUploadRequest(Message& msg);
		void sendDownloadRequest(Message& msg);

		void sendSessionStartAck();
		void sendSessionCompleteAck();

		void sendChunkUploadAck();
		void sendChunkDownloadAck(); 

		void sendMetadataUploadAck();
		void sendMetadataDownloadAck();

		void sendChunkUploadCompleteAck();
		void sendChunkDownloadCompleteAck(); 

		void sendMetadataUploadCompleteAck();
		void sendMetadataDownloadCompleteAck();

	private:
		UploadModel* model_;
		Connection* pCon_;
		void sendTransferAck(MessageOpCode opcode, unsigned short completionFlag);
		void setRequestProperties(Message& reqMsg, Message& triggerMsg);
	};

	class TransferCompletionListener: public CompletionListener {
	public:
		TransferCompletionListener(unsigned short targetPort);
		~TransferCompletionListener();
		virtual void notify(UploadModel* source);
	private:
		ConnPoint* cpLocal_;
		ConnPoint* cpRemote_;
		Connection* conInt_;
	};
}
