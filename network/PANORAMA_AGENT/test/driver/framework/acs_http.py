#!/usr/bin/python

from BaseHTTPServer import BaseHTTPRequestHandler, HTTPServer
import threading, thread
from Queue import Queue
import string
from fw_common import acs_logger, acs_io_logger, fw_dbg
from socket import gethostname, gethostbyname
from time import sleep


def passphrase_cb(max_len, prompt_twice, user_data):
    return 'coucou'

class acs_http:
    
    def __init__(self, server_address=('',0), ssl=False):

        self.server = HTTPServer(server_address, AcsHTTPRequestHandler)
        self.server.acs = self
        
        self.ssl = ssl
        
        self.url = ''

        if ssl == True:
            from OpenSSL import SSL
            acs_logger.debug("Use SSL!")
            ctx = SSL.Context(SSL.SSLv23_METHOD)
            # server.pem's location (containing the server private key and
            # the server certificate).
            private_key = '../02_python_acs_privkey.pem'
            certificate  = '../02_python_acs_cert.pem'
            ctx.set_passwd_cb(passphrase_cb)
            ctx.use_privatekey_file (private_key)
            ctx.use_certificate_file(certificate)
            self.server.socket = SSL.Connection(ctx, self.server.socket)
            self.url += 'https://'
                     
        else:
            acs_logger.debug("Don't use SSL!")
            self.url += 'http://'
        
        port = self.server.socket.getsockname()[1]
        self.url += gethostbyname(gethostname()) + ':%d'%port
        self._thread=None
                        
    def put(self, msg):
        """ put message in outgoing queue
        
            never blocks, raises Full exception
        """
        #marks an item is processed - exception may occur if called without 
        #prior 'get' 
        try:
            self.receivedQueue.task_done()
        except:
            pass;
        self.sendingQueue.put(msg, block=False)  
        
    def get(self, timeout=10):
        if fw_dbg:
            timeout=None
        return self.receivedQueue.get(timeout=timeout)

    def start_serving(self):
        # creating new queues to avoid dirty data from previous runs
        # the queue of received data from the client
        self.receivedQueue = Queue(1)
        # the queue of data to send to the client
        self.sendingQueue = Queue(1)
        if self._thread is not None:
            raise Exception('already serving')
        self._thread=_ServerThread()
        self._thread.server=self.server
        self._thread.start()
        

    def stop_serving(self):
        #tweak: put something in the out-queue to free if in wait
        try:
            self.put('')
        except:
            pass
        self.server.shutdown()
        self._thread.join()
        self._thread=None

    def ignore_post(self):
        self.receivedQueue.task_done()
        self.sendingQueue.put("error")

class AcsHTTPRequestHandler(BaseHTTPRequestHandler):

    def log_message(self, format, *args):
        pass

    def do_POST(self):
        acs = self.server.acs
        acs_logger.debug('Receiving POST from CPE')        
        content_length = string.atoi(self.headers.dict["content-length"])
        raw_post_data = self.rfile.read(content_length)
        
        acs_io_logger.debug('IN:\n' + raw_post_data)
        
        #wait until queue is empty and processed - waiting for 'task_done'
        acs.receivedQueue.join()
        acs.receivedQueue.put(raw_post_data)
        
        data = acs.sendingQueue.get()
        acs_io_logger.debug('OUT:\n')
        
        try:
            if data == "error":
                self.send_response(500, 'Failure simulation')
                self.send_header('Content-length', 0)
                self.end_headers()
                acs_io_logger.debug("Error response")
            elif len(data) == 0:
                self.send_response(204, 'No Content')
                self.send_header('Content-length', 0)
                self.end_headers()
                acs_io_logger.debug("EMPTY envelope")
            else:
                acs_io_logger.debug(data)
                self.send_response(200, 'OK')
                self.send_header('Content-type','text/xml')
                self.send_header('Content-length', len(data))
                self.end_headers()
                
                self.wfile.write(data)
                self.wfile.flush()
        except:
            pass

class _ServerThread(threading.Thread):

    def run(self):
        try:
            acs_logger.debug("Starting server thread")
            #server attribute is set in start_serving()
            self.server.serve_forever()
            acs_logger.debug("Exiting server thread") 
        except KeyboardInterrupt:
            acs_logger.debug("keyboard caught in server thread")
            thread.interrupt_main()
        finally:
            thread.exit()

