#include "stdafx.h"


using namespace xArchiver;

static const char REMOTE_ADDR[]=SERVER_ADDR;
static const unsigned short REMOTE_PORT = SERVER_PORT;
static const unsigned short LOCAL_PORT = CLIENT_HANDSHAKE_PORT;

static const unsigned short REMOTE_PORT2 = SERVER_PORT;
static const unsigned short LOCAL_PORT2 = CLIENT_UPLOAD_PORT;

static const unsigned short REMOTE_PORT3 = SERVER_PORT;
static const unsigned short LOCAL_PORT3 = CLIENT_DOWNLOAD_PORT;

#define error(msg) do { \
	printf("%s\n", msg); \
	return 1; \
} while (0)


int XAR_run() {
		ConnPoint localCP1(NULL, LOCAL_PORT);
		ConnPoint remoteCP1(REMOTE_ADDR, REMOTE_PORT);
		Connection conn1(localCP1, remoteCP1, NULL);

		ConnPoint localCP2(NULL, LOCAL_PORT2);
		ConnPoint remoteCP2(NULL, 0);
		Connection conn2(localCP2, remoteCP2, NULL);

		ConnPoint localCP3(NULL, LOCAL_PORT3);
		ConnPoint remoteCP3(NULL, 0);
		Connection conn3(localCP3, remoteCP3, NULL);

		UploadModel model;

		UploadView view(&model, &conn1);

		TransferCompletionListener uploadCompletionListener(LOCAL_PORT2);
		TransferCompletionListener downloadCompletionListener(LOCAL_PORT3);

		model.setUploadCompletionListener(&uploadCompletionListener);
		model.setDownloadCompletionListener(&downloadCompletionListener);

		UploadRequestController reqController(model, view);
		conn1.setMessageHandler(&reqController);

		UploadController uploadController(model, view);
		conn2.setMessageHandler(&uploadController);

		DownloadController downloadController(model, view);
		conn3.setMessageHandler(&downloadController);

		Messaging messaging;

		if (!messaging.add(conn1))
			error("error adding connection 1");		

		if (!messaging.add(conn2))
			error("error adding connection 2");		

		if (!messaging.add(conn3))
			error("error adding connection 2");		

		if(!PscAdapter::notifyReady())
			error("PscAdapter::notifyReady() error");

		if (!messaging.run())
			error("run() error");

		return 0;
}
