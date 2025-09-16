/*****************************************************************************\
	Copyright (C) 2003  : NDS Ltd.

	P R O P R I E T A R Y        C O N F I D E N T I A L

	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.

	===========================================================================
	\Implementation details: This file implements the PC server. To compile
	(assuming normal paths) run:

	gcc -Wall -I../inc -I../../../include -o xdebug-server xdebug-server.c

	This will work on either Linux or Cygwin.

\*****************************************************************************/

/*****************************************************************************\
	\Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>

/* project include files */

/* Fix conflict with unistd.h */
#ifdef X_OK
#undef X_OK
#endif											 /* X_OK */

#include "xdebug-server.h"
#include "xtvtypes.h"

/*****************************************************************************\
	\Definitions
\*****************************************************************************/

#define SERVER_PORT 4083
#define QUEUE 10

/*****************************************************************************\
	\Globals
\*****************************************************************************/

/* version string for WHAT.COM */
const char     *XDEBUG_SERVER_VersionString = "@(#) XTVSer: XDebug Server version 1.0";

/*****************************************************************************\
	\Variables
\*****************************************************************************/

/*****************************************************************************\
	\Functions prototypes
\*****************************************************************************/

static void     child_thread(int pid, int fd);
static int      get_identification(int fd, int msg_len, IDENTIFICATION * identification);
static int      get_operation(int fd, int msg_len, OPERATION * operation);
static int      get_end_operation(int fd, int msg_len);
static void     send_ack(int fd);
static unsigned char get_msg_type(int fd);
static int      get_length(int fd);
static int      check_auth(int fd, int msg_len);
static int      check_AYS(int fd, int msg_len);
static int      end_session(int fd, int msg_len);
static void     save_file(int fd, int len, char * filename);
static void     sigchld_handler(int s);
static void     recv_ck(int fd, char *buf, int bytes_wanted, int flags);
static void     do_operation(int fd, IDENTIFICATION * identification, OPERATION * operation);
static int      send_get_file_info(int fd, FILE_INFO * file_info);
static int      get_file_info(int fd, FILE_INFO * file_info);
static int get_file(int fd, IDENTIFICATION * identification, FILE_INFO * file_info);
static int send_get_file(int fd, FILE_INFO * file_info);

/*****************************************************************************\
	\Functions bodies
\*****************************************************************************/

static void sigchld_handler(int s)
{
	while (waitpid(-1, NULL, WNOHANG) > 0) ;
}

int main(int argc, char *argv[])
{
	int             main_fd;
	int             new_fd;

	struct sockaddr_in host_addr;
	struct sockaddr_in client_addr;
	socklen_t       sin_size;
	struct sigaction sa;
	int             i;
	int             pid;

	printf("Welcome: This is %s\n", XDEBUG_SERVER_VersionString + 5);

	/* Open the main socket */
	if ((main_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		perror("Can't create the main socket!");
		exit(1);
	}

	/* Avoid the dreaded "address already in use messages */
	i = 1;
	if (setsockopt(main_fd, SOL_SOCKET, SO_REUSEADDR, &i, sizeof (int)) == -1) {
		perror("Can't set the main socket as SO_REUSEADDR");
		exit(1);
	}

	host_addr.sin_family = AF_INET;
	host_addr.sin_port = htons(SERVER_PORT);
	host_addr.sin_addr.s_addr = INADDR_ANY;
	memset(host_addr.sin_zero, 0, sizeof (host_addr.sin_zero));

	if (bind(main_fd, (struct sockaddr *) &host_addr, sizeof (host_addr)) == -1) {
		perror("Can't BIND the main socket");
		exit(1);
	}

	if (listen(main_fd, QUEUE) == -1) {
		perror("Can't listen to the main socket");
		exit(1);
	}

	/* Prevent children from turning into zombie processes */
	sa.sa_handler = sigchld_handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = SA_RESTART;
	if (sigaction(SIGCHLD, &sa, NULL) == -1) {
		perror("Can't set SIGCHLD");
		exit(1);
	}

	while (1) {
		sin_size = sizeof (client_addr);
		if ((new_fd = accept(main_fd, (struct sockaddr *) &client_addr, &sin_size)) == -1) {
//      perror("Accept returned an error! Continuing anyway...");
			/* This might fail if we loop too fast, but it's OK */
			continue;
		}

		/* Clear errno before entering the child */
		errno = 0;

		if (fork() == 0) {
			/* Child (actual server) */
			pid = getpid();
			printf("%d\tNew connection received from %s\n", pid, inet_ntoa(client_addr.sin_addr));
			/* The child doesn't need the listener */
			close(main_fd);
			child_thread(pid, new_fd);
			printf("%d\tKilling the child thread cleanly...\n", pid);
			exit(0);
		}
		/* The parent no longer needs new_fd */
		close(new_fd);
	}
	/* Unreachable code */
	return 0;
}

void child_thread(int pid, int fd)
{
	unsigned char   msg_type;
	int             msg_len;
	IDENTIFICATION  identification;
	OPERATION       operation;
	int             status;

	/* The child always follows a well defined order. Any violations and we quit! */

	if ((msg_type = get_msg_type(fd)) != AUTH_MSG) {
		printf("%d\tQuitting: Must begin with an AUTH, not %d!\n", pid, msg_type);
		close(fd);
		exit(1);
	}
	msg_len = get_length(fd);
	if ((status = check_auth(fd, msg_len)) != 0) {
		printf("%d\tQuitting: AUTH failed! (%d)!\n", pid, status);
		close(fd);
		exit(1);
	}

	/* Acknowlege the successful AUTH */
	send_ack(fd);

	/* Authenticated */

	if ((msg_type = get_msg_type(fd)) != IDENTIFICATION_MSG) {
		printf("%d\tQuitting: Must have an IDENTIFICATION after auth, not %d!\n", pid, msg_type);
		close(fd);
		exit(1);
	}
	msg_len = get_length(fd);
	if ((status = get_identification(fd, msg_len, &identification)) != 0) {
		printf("%d\tQuitting: Invalid IDENTIFICATION (%d)!\n", pid, status);
		close(fd);
		exit(1);
	}

	/* Acknowlege the successful IDENTIFICATION */
	send_ack(fd);

	printf("%d\tSTB id is %lu 0x%lX\n", pid, identification.id, identification.id);
	printf("%d\tSTB's local IP address is %s\n", pid, identification.ip);

	/* Identified */

	while ((msg_type = get_msg_type(fd)) == OPERATION_MSG) {
		msg_len = get_length(fd);
		if ((status = get_operation(fd, msg_len, &operation)) != 0) {
			printf("%d\tQuitting: Invalid OPERATION / Failure (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}

		/* Acknowlege the successful Operation Request */
		send_ack(fd);

		/* Request whatever this operation requires */
		do_operation(fd, &identification, &operation);

		if ((msg_type = get_msg_type(fd)) != END_OPERATION_MSG) {
			printf("%d\tQuitting: Must have an END_OPERATION after an operation, not %d!\n", pid, msg_type);
			close(fd);
			exit(1);
		}
		msg_len = get_length(fd);

		if ((status = get_end_operation(fd, msg_len)) != 0) {
			printf("%d\tQuitting: END_OPERATION Failed (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}

		/* Acknowlege the successful End Operation Request */
		send_ack(fd);
	}

	/* We already got the next message type, and it wasn't an OPERATION_MSG */
	if (msg_type != END_OF_SESSION) {
		printf("%d\tQuitting: Must have an END_OF_SESSION when there are no more operations, not %d!\n", pid, msg_type);
		close(fd);
		exit(1);
	}
	msg_len = get_length(fd);
	if ((status = end_session(fd, msg_len)) != 0) {
		printf("%d\tQuitting: Invalid END_OF_SESSION (%d)!\n", pid, status);
		close(fd);
		exit(1);
	}

	printf("%d\tConnection Done!\n", pid);
	close(fd);
	exit(0);
}

void recv_ck(int fd, char *buf, int bytes_wanted, int flags)
{
	int             bytes_read;

	bytes_read = recv(fd, buf, bytes_wanted, flags);

	if (bytes_read < 0) {
		perror("RECV failed!");
		close(fd);
		exit(0);
	}

	if (bytes_read != bytes_wanted) {
		printf("The wrong number of bytes were received (R:%d E:%d)!\n", bytes_read, bytes_wanted);
		close(fd);
		exit(0);
	}
	return;
}

int get_identification(int fd, int msg_len, IDENTIFICATION * identification)
{
	int             bytes_wanted = IDENTIFICATION_LEN;
	char            msg[IDENTIFICATION_LEN];
	int             id;

	if (msg_len != IDENTIFICATION_LEN) {
		printf("Wrong length received for an IDENTIFICATION message\n");
		return 1;
	}

	recv_ck(fd, msg, bytes_wanted, 0);

	memcpy(&id, msg, 4);
	identification->id = ntohl(id);

	memset(identification->ip, 0, 16);
	memcpy(identification->ip, msg + 4, 16);

	return 0;
}

int get_operation(int fd, int msg_len, OPERATION * operation)
{
	char            msg[OPERATION_LEN];
	int bytes_wanted = OPERATION_LEN;
	int             tmp;

	if (msg_len != OPERATION_LEN) {
		printf("Wrong length received for an OPERATION message\n");
		return 1;
	}

	recv_ck(fd, msg, bytes_wanted, 0);

	memcpy(&tmp, msg, 4);
	operation->operation = ntohl(tmp);

	memcpy(&tmp, msg + 4, 4);
	operation->param = ntohl(tmp);

	memcpy(operation->str, msg + 8, OPERATION_STR_LEN);

	return 0;
}

void save_file(int fd, int len, char * filename)
{
	int             bytes_wanted=8192;
	char            buf[8192];
	FILE           *fp;
	int             total_read = 0;
	int             bytes_read;
	unsigned char   cur_percent = 0;
	unsigned char   last_percent = 0;

	bytes_wanted = sizeof (buf);

	fp = fopen(filename, "w+");
	printf("About to get a file of %d bytes...\n",len);
	while (1) {
		bytes_wanted = ((len-total_read) > 8192) ? 8192 : len - total_read;

		bytes_read = recv(fd, &buf, bytes_wanted, 0);
		total_read += bytes_read;
		if (total_read == len) {
			printf("Finished: Got %d bytes!\n", len);
			break;
		}

		if (total_read > len) {
			printf("Yikes! Ran off the edge!\n");
			exit(1);
		}

		if (bytes_read <= 0) {
			perror("recv failed(GF)!");
			exit(0);
		}
		cur_percent = (unsigned char) ((total_read / 10) / (len / 1000));
		if (cur_percent != last_percent) {
			last_percent = cur_percent;
			printf("%d%% completed\n", cur_percent);
		}
		fwrite(buf, 1, bytes_read, fp);
		fflush(fp);
	}
	fclose(fp);
	return;
}

unsigned char get_msg_type(int fd)
{

	unsigned char   msg[1];
	int             bytes_wanted = 1;
	recv_ck(fd, msg, bytes_wanted, 0);

	return (int) msg[0];
}

int get_length(fd)
{
	unsigned char   msg[4];
	int             bytes_wanted = 4;
	int             length;

	recv_ck(fd, msg, bytes_wanted, 0);

	memcpy(&length, msg, 4);
	return ntohl(length);
}

int end_session(int fd, int msg_len)
{
	if (msg_len != END_SESSION_LEN) {
		printf("Wrong length received for an END SESSION message\n");
		return 1;
	}

	printf("Ending Session (well, not really, since the logic is not implemented)!\n");
	return 0;
}

int get_end_operation(int fd, int msg_len)
{
	if (msg_len != END_OPERATION_LEN) {
		printf("Wrong length received for an END_OPERATION message\n");
		return 1;
	}

	printf("Ending Operation (well, not really, since the logic is not implemented)!\n");
	return 0;
}

int check_AYS(int fd, int msg_len)
{
	if (msg_len != AT_YOUR_SERVICE_LEN) {
		printf("Wrong length received for an AT_YOUR_SERVICE message\n");
		return 1;
	}

	return 0;
}

int check_auth(int fd, int msg_len)
{
	if (msg_len != AUTH_LEN) {
		printf("Wrong length received for an AUTH message\n");
		return 1;
	}

	printf("Skipping AUTH; not implemented!\n");
	return 0;
}

void send_ack(fd)
{

	unsigned char   buf[5];

	buf[0] = ACK_MSG;
	memset(&buf[1], 0, 4);
	if (send(fd, buf, sizeof (buf), 0) < 0) {
		perror("send (ACK) failed!");
		exit(1);
	}
	return;
}
void process_epg_report(int fd, IDENTIFICATION * identification, OPERATION * operation)
{
	int             cur_file;
	FILE_INFO       file_info;
	unsigned char   msg_type;
	int             msg_len;
	int             status;
	int             pid = getpid();
	int files[42];

	for (cur_file = 0; cur_file < 42; cur_file++) {
		memset(&file_info, 0, sizeof (FILE_INFO));
		strcpy(file_info.drive, "A:");
		strcpy(file_info.dir, "\\");
		sprintf(file_info.filename, "DBG_%d.LOG", cur_file);

		if ((status = send_get_file_info(fd, &file_info)) != 0) {
			printf("%d\tQuitting: Couldn't send request for file info! (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}
		if ((status = get_file_info(fd, &file_info)) != 0) {
			printf("%d\tQuitting: AYS failed! (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}

		if (file_info.exists) {
			printf("%d\t%s%s%s: %lu:%ld\n", pid, file_info.drive, file_info.dir, file_info.filename, file_info.hi_size, file_info.low_size);
			files[cur_file] = 1;
		} else {
			printf("%d\t%s%s%s: Not Found\n", pid, file_info.drive, file_info.dir, file_info.filename);
			files[cur_file] = 0;
		}

		/* Can't send another request until the STB is AYS */
		msg_type = get_msg_type(fd);
		if (msg_type != AT_YOUR_SERVICE_MSG) {
			printf("%d\tQuitting: Expected AYS, not (%d)!\n", pid, msg_type);
			close(fd);
			exit(1);
		}
		msg_len = get_length(fd);
		if ((status = check_AYS(fd, msg_len)) != 0) {
			printf("%d\tQuitting: AYS failed! (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}
	}

	for (cur_file = 0; cur_file < 42; cur_file++) {
		if (files[cur_file] == 1) {
		memset(&file_info, 0, sizeof (FILE_INFO));
		strcpy(file_info.drive, "A:");
		strcpy(file_info.dir, "\\");
		sprintf(file_info.filename, "DBG_%d.LOG", cur_file);

		if ((status = send_get_file(fd, &file_info)) != 0) {
			printf("%d\tQuitting: Couldn't send request for file! (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}
		if ((status = get_file(fd, identification, &file_info)) != 0) {
			printf("%d\tQuitting: get_file failed! (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}
		/* Can't send another request until the STB is AYS */
		msg_type = get_msg_type(fd);
		if (msg_type != AT_YOUR_SERVICE_MSG) {
			printf("%d\tQuitting: Expected AYS, not (%d)!\n", pid, msg_type);
			close(fd);
			exit(1);
		}
		msg_len = get_length(fd);
		if ((status = check_AYS(fd, msg_len)) != 0) {
			printf("%d\tQuitting: AYS failed! (%d)!\n", pid, status);
			close(fd);
			exit(1);
		}
		}
	}


	return;
}

void do_operation(int fd, IDENTIFICATION * identification, OPERATION * operation)
{
	unsigned char   msg_type;
	int             msg_len;
	int             status;
	unsigned char   buf[5];
	int             pid = getpid();

	msg_type = get_msg_type(fd);
	if (msg_type != AT_YOUR_SERVICE_MSG) {
		printf("%d\tQuitting: Expected AYS, not (%d)!\n", pid, msg_type);
		close(fd);
		exit(1);
	}
	msg_len = get_length(fd);
	if ((status = check_AYS(fd, msg_len)) != 0) {
		printf("%d\tQuitting: AYS failed! (%d)!\n", pid, status);
		close(fd);
		exit(1);
	}

	switch (operation->operation) {
	case EPG_OPERATION:
		process_epg_report(fd, identification, operation);
		break;
	default:
		printf("Skipping this operation, because I'm too lazy to write it now...!\n");
		printf("It was asked to do 0x%lX (0x%lX:%s)\n", operation->operation, operation->param, operation->str);
		break;
	}

	/* No More Messages */
	buf[0] = NO_FURTHER_REQUESTS_MSG;
	memset(&buf[1], 0, 4);
	if (send(fd, buf, sizeof (buf), 0) < 0) {
		perror("send (NFR) failed!");
		exit(1);
	}

	/* The No Further Request is ACK'ed with an END OPERATION */

	return;
}

int send_get_file_info(int fd, FILE_INFO * file_info)
{
	char            buf[5 + GET_FILE_INFO_LEN];
	int             tmp;

	buf[0] = GET_FILE_INFO_MSG;

	tmp = htonl(GET_FILE_INFO_LEN);
	memcpy(&buf[1], &tmp, 4);

	memcpy(&buf[5], file_info->drive, DRIVE_STR_LEN);
	memcpy(&buf[5] + DRIVE_STR_LEN, file_info->dir, DIR_STR_LEN);
	memcpy(&buf[5] + DRIVE_STR_LEN + DIR_STR_LEN, file_info->filename, FILE_STR_LEN);

	if (send(fd, buf, sizeof (buf), 0) < 0) {
		perror("send (GFI) failed!");
		return 1;
	}
	return 0;
}

int send_get_file(int fd, FILE_INFO * file_info)
{
	char            buf[5 + GET_FILE_INFO_LEN];
	int             tmp;

	buf[0] = GET_FILE_MSG;

	tmp = htonl(GET_FILE_LEN);
	memcpy(&buf[1], &tmp, 4);

	memcpy(&buf[5], file_info->drive, DRIVE_STR_LEN);
	memcpy(&buf[5] + DRIVE_STR_LEN, file_info->dir, DIR_STR_LEN);
	memcpy(&buf[5] + DRIVE_STR_LEN + DIR_STR_LEN, file_info->filename, FILE_STR_LEN);

	if (send(fd, buf, sizeof (buf), 0) < 0) {
		perror("send (GF) failed!");
		return 1;
	}
	return 0;
}


int get_file_info(int fd, FILE_INFO * file_info)
{
	int             bytes_wanted = FILE_INFO_LEN;
	char            buf[FILE_INFO_LEN];
	int             tmp;
	unsigned char   msg_type;
	int             msg_len;
	int             pid = getpid();

	if ((msg_type = get_msg_type(fd)) != FILE_INFO_MSG) {
		printf("%d\tQuitting: Expecting a FILE_INFO_MSG, not %d!\n", pid, msg_type);
		return 1;
	}

	msg_len = get_length(fd);
	if (msg_len != FILE_INFO_LEN) {
		printf("%d\tQuitting: Wrong length for msg_len (0x%X, not %d)!\n", pid, msg_len, FILE_INFO_LEN);
		return 1;
	}

	recv_ck(fd, buf, bytes_wanted, 0);

	memcpy(file_info->drive, &buf[0], DRIVE_STR_LEN);
	memcpy(file_info->dir, &buf[DRIVE_STR_LEN], DIR_STR_LEN);
	memcpy(file_info->filename, &buf[DRIVE_STR_LEN + DIR_STR_LEN], FILE_STR_LEN);

	memcpy(&tmp, &buf[DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN], 4);
	file_info->hi_size = ntohl(tmp);
	memcpy(&tmp, &buf[DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN + 4], 4);
	file_info->low_size = ntohl(tmp);
	memcpy(&tmp, &buf[DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN + 8], 4);
	file_info->exists = ntohl(tmp);

	return 0;
}


int get_file(int fd, IDENTIFICATION * identification, FILE_INFO * file_info)
{
	unsigned char   msg_type;
	int             msg_len;
	int             pid = getpid();
	char filename[255];


	if ((msg_type = get_msg_type(fd)) != FILE_MSG) {
		printf("%d\tQuitting: Expecting a FILE_MSG, not %d!\n", pid, msg_type);
		return 1;
	}

	msg_len = get_length(fd);

	sprintf(filename,"%s_%s",identification->ip,file_info->filename);
	save_file(fd, msg_len, filename);

	return 0;
}
