#include "stdafx.h"


namespace xArchiver {

class Ready4Download : public MessageState {
public:
	static Ready4Download& getInstance() {
		static Ready4Download instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	Ready4Download() {}
	Ready4Download(const Ready4Download&) {}
};


class DownloadingMetadata : public MessageState {
public:
	static DownloadingMetadata& getInstance() {
		static DownloadingMetadata instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	DownloadingMetadata() {}
	DownloadingMetadata(const DownloadingMetadata&) {}
};


class ContentDownload : public MessageState {
public:
	static ContentDownload& getInstance() {
		static ContentDownload instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	ContentDownload() {}
	ContentDownload(const ContentDownload&) {}
};


class DownloadingChunk : public MessageState {
public:
	static DownloadingChunk& getInstance() {
		static DownloadingChunk instance;
		return instance;
	}

	virtual void handle(Message& msg, MessageSM& sm);
private:
	DownloadingChunk() {}
	DownloadingChunk(const DownloadingChunk&) {}
};



void Ready4Download::handle(Message& msg, MessageSM& sm) {
	DownloadController& upSM = (DownloadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_DOWNLOAD_METADATA:
			upSM.getView().sendMetadataDownloadAck();
			upSM.getModel().startMetadataDownload(msg);
			setState(sm, DownloadingMetadata::getInstance());
			break;

		case MSG_DOWNLOAD_CHUNK:
			upSM.getView().sendChunkDownloadAck();
			upSM.getModel().startChunkDownload(msg);
			setState(sm, DownloadingChunk::getInstance());
			break;
	}
}

void DownloadingMetadata::handle(Message& msg, MessageSM& sm) {
	DownloadController& upSM = (DownloadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_ACK:
			upSM.getView().sendMetadataDownloadCompleteAck();
			setState(sm, Ready4Download::getInstance());
			break;
	}
}


void ContentDownload::handle(Message& msg, MessageSM& sm) {
	DownloadController& upSM = (DownloadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_DOWNLOAD_CHUNK:
			upSM.getView().sendChunkDownloadAck();
			upSM.getModel().startChunkDownload(msg);
			setState(sm, DownloadingChunk::getInstance());
			break;
		case MSG_SESSION_COMPLETE:
			upSM.getView().sendSessionCompleteAck();
			upSM.getModel().setSessionID(0xFFFF);
			upSM.getModel().setPSCStatus(E_ARCH_LOCAL);
			setState(sm, Ready4Download::getInstance());
			break;
	}
}

void DownloadingChunk::handle(Message& msg, MessageSM& sm) {
	DownloadController& upSM = (DownloadController&)sm;
	switch (msg.getOpCode()) {
		case MSG_ACK:
			upSM.getView().sendChunkDownloadCompleteAck();
			setState(sm, ContentDownload::getInstance());
			break;
	}
}


DownloadController::DownloadController(UploadModel& model, UploadView& view) :
XarchiverController(Ready4Download::getInstance(), model, view) {
}


}


