#include "stdafx.h"

// void set_socket(
//			  _in_ int				sock
//			  );
BMOCK_VOID_FUNCTION(set_socket, 1, 
			   (IN(int, sock)));

//void set_tftp_server(
//			_in_ char* addr, 
//			_in_ int port
//			);
BMOCK_VOID_FUNCTION(set_tftp_server, 2, 
					(IN(const char*, addr), IN(int, port)));


// void sendfile(
//			  _in_ xtvfsFile		filehandle,
//            _in_ char*			name,
//            _in_ char*			mode
//			  );
BMOCK_VOID_FUNCTION(tftp_sendfile, 3, 
			   (IN(int, filehandle), 
			   IN(const char*, name), 
			   IN(const char*, mode)));

// void recvfile(
//			  _in_ xtvfsFile		filehandle,
//            _in_ char*			name,
//            _in_ char*            mode
//			  );
BMOCK_VOID_FUNCTION(tftp_recvfile, 3, 
			   (IN(int, filehandle), 
			   IN(const char*, name), 
			   IN(const char*, mode)));


// void set_progress_callback(
//				progress_callback* cb, 
//				void* udata);
BMOCK_VOID_FUNCTION(set_progress_callback, 2,
					(IN_PTR(progress_callback*, cb),
					 IN(char* , udata)));


