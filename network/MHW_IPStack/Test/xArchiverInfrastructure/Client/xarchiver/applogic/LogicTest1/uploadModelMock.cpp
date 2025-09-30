#include "stdafx.h"

using namespace xArchiver;

BMOCK_CONSTRUCTOR(UploadModel, 0, ());

BMOCK_VOID_FUNCTION(UploadModel::startChunkUpload, 1, (IN(Message&, msg)));
BMOCK_VOID_FUNCTION(UploadModel::startChunkDownload, 1, (IN(Message&, msg)));
BMOCK_VOID_FUNCTION(UploadModel::startMetadataUpload, 1, (IN(Message&, msg)));
BMOCK_VOID_FUNCTION(UploadModel::startMetadataDownload, 1, (IN(Message&, msg)));
BMOCK_VOID_FUNCTION(UploadModel::setUploadCompletionListener, 1, (IN_PTR(CompletionListener*, l)));
BMOCK_VOID_FUNCTION(UploadModel::setDownloadCompletionListener, 1, (IN_PTR(CompletionListener*, l)));
BMOCK_VOID_FUNCTION(UploadModel::setSessionID, 1, (IN(tSessionID, sid)));
BMOCK_FUNCTION(tSessionID, UploadModel::getSessionID, 0, ());
BMOCK_FUNCTION(bool, UploadModel::setLocalFolder, 1, (IN(const unsigned char*, folder)));
BMOCK_FUNCTION(const unsigned char*, UploadModel::getLocalFolder, 0, ());
BMOCK_VOID_FUNCTION(UploadModel::setOperation, 1, (IN(ModelOperation, op)));
BMOCK_VOID_FUNCTION(UploadModel::setActiveEntry, 2, (IN(unsigned long, catalogHanddle), IN(unsigned short, programHandle)));
BMOCK_FUNCTION(unsigned long, UploadModel::getClientID, 0, ());
BMOCK_VOID_FUNCTION(UploadModel::setPSCStatus, 1, (IN(unsigned short, status)));
BMOCK_VOID_FUNCTION(UploadModel::getContentID, 3, (IN(unsigned short, serviceKey), 
									  IN(unsigned long, nominalTime),
									  OUT(unsigned char*, buff)));


BMOCK_CONSTRUCTOR(UploadView, 2, (IN_PTR(UploadModel*, model), IN_PTR(Connection*, pCon)));
BMOCK_DESTRUCTOR(UploadView);

BMOCK_VOID_FUNCTION(UploadView::sendUploadRequest, 1, (IN(Message&, msg)));
BMOCK_VOID_FUNCTION(UploadView::sendDownloadRequest, 1, (IN(Message&, msg)));

BMOCK_VOID_FUNCTION(UploadView::sendSessionStartAck, 0, ());
BMOCK_VOID_FUNCTION(UploadView::sendSessionCompleteAck, 0, ());

BMOCK_VOID_FUNCTION(UploadView::sendChunkUploadAck, 0, ());
BMOCK_VOID_FUNCTION(UploadView::sendChunkDownloadAck, 0, ());

BMOCK_VOID_FUNCTION(UploadView::sendMetadataUploadAck, 0, ());
BMOCK_VOID_FUNCTION(UploadView::sendMetadataDownloadAck, 0, ());

BMOCK_VOID_FUNCTION(UploadView::sendChunkUploadCompleteAck, 0, ());
BMOCK_VOID_FUNCTION(UploadView::sendChunkDownloadCompleteAck, 0, ());

BMOCK_VOID_FUNCTION(UploadView::sendMetadataUploadCompleteAck, 0, ());
BMOCK_VOID_FUNCTION(UploadView::sendMetadataDownloadCompleteAck, 0, ());
