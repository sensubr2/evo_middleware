#!/opt/python/bin/python

import logging
import logging.config

import string,cgi,time
from socket import gethostname
from BaseHTTPServer import BaseHTTPRequestHandler, HTTPServer
import urlparse, re, optparse

import sys
sys.path.append('/user/sandeepps/lib/python')

import simplejson as json

from PIL import ImageFont,Image,ImageDraw
import cStringIO

import sys
import Queue
import os,BaseHTTPServer,SocketServer,threading
import random, time
import utilLib


# for multi threading:
_MultiThreading = False

VersionStr = "0.5"
logging.config.fileConfig("logger.conf")
logger = logging.getLogger("httpServer")

if _MultiThreading:
    class ThreadedServer(SocketServer.ThreadingMixIn,BaseHTTPServer.HTTPServer):
        """Handle requests in a separate thread."""
        pass

BIBO_INPUT_FILE = "biboData.py"
   
   
class MyHandler(BaseHTTPServer.BaseHTTPRequestHandler):
    
    biboDict = None
            
    #--------------------------------------------------------------#
            

    #--------------------------------------------------------------#
    # fixes a bug with HTTP that occasionally causes the STB to get a delayed response (+12 seconds) from the simulator
    def address_string(self): 
        host, port = self.client_address[:2]
        return str(host) 

    def send_headers(self, retCode,retType):
        self.send_response(retCode)
        self.send_header('Content-Type',retType) 
        self.end_headers()
    #--------------------------------------------------------------#
    
    def handle_request(self, headerOnly = False):
        url = self.path
        if url in MyHandler.biboDict.keys():
            answer = MyHandler.biboDict[url]

            ans_len = len(answer)

            retStr = answer[0]

            i = 0
			
            if ans_len > 5:
				content_len = int(self.headers.getheader('content-length'))
				post_body = self.rfile.read(content_len)

				while i < (ans_len-5):
					logger.debug(" [i]  : "+ str([i]))
					logger.debug("answer [i] msg : "+ str(answer[i]))
					if answer[i] in post_body :
						retStr = answer[i+1]
						break
					i = i+2   

            retType = answer[ans_len-4]
            retCode = answer[ans_len-3]
            maxDelay = answer[ans_len-2]
            minDelay = answer[ans_len-1]

            logger.debug("maxDelay msg : "+ str(maxDelay))
            logger.debug("minDelay msg : "+ str(minDelay))
            logger.debug("retCode msg : "+ str(retCode))
            logger.debug("retType msg : "+ str(retType))
			
            if maxDelay > 0:
                delay = random.randint(minDelay, maxDelay)
                logger.debug("applying delay of " + str(delay) + " msec")
                time.sleep(delay/1000.0)
            self.send_headers(retCode, retType)
            if not headerOnly:
                self.wfile.write(utilLib.dict2json(retStr))
        else:
            # nothing matched...   
            self.send_headers(404, 'text/plain')
        return

    # --------------------------------------------------------- #
    def send_images_headers(self, retCode,retType,ttl=180,size=1024):
        self.send_response(retCode)
        logger.debug("-------------- send_image_headers ---------------")
        self.send_header('Content-Type',retType)
        self.send_header('Cache-Control', 'public')
        self.send_header('X-Cache-TTL', ttl)
        self.send_header('Content-Length', size)
        logger.debug("header setting : ")
        logger.debug("Cache-Control : public")
        logger.debug("X-Cache-TTL : "+ str(ttl))
        logger.debug("Content-Length : " + str(size))
        logger.debug("Header done")
        self.end_headers()		
		
        
    #--------------------------------------------------------------#
    '''
        This function will return a PNG image created dynamicaly based
        on the part of the URL following /images/.
        Temp images are not saved (all is memory based).
		in URL is mandatory to insert /images/ttl=
    '''
    def handleImageRequest(self, path, downloadImage):
        logger.info("got image request")
        url = urlparse.urlparse(path)
        reObj = re.search("/images/\d*(.*png)", url.path)
        text = reObj.group(1)
        qs = urlparse.parse_qs(url.query)
        def_ttl = 180

        ttl = str(qs.get('ttl',[def_ttl])[0])
        if text != "Big_Dummy_Picture.png":
            logger.debug("creating image for text = " + text)
            img=Image.new("RGBA", (180,260),(120,120,120))
            draw = ImageDraw.Draw(img)
            draw.text((20, 20),text,(255,255,0))
            draw = ImageDraw.Draw(img)
            draw.text((60, 100),"TTL =" + ttl,(255,255,0))
            draw = ImageDraw.Draw(img)
        else:
            logger.debug("getting image from server for text = " + text)
            BIG_DUMMY_PICTURE = 'Big_Dummy_Picture.png'
            f = open(BIG_DUMMY_PICTURE, "rb")
            img=Image.open(f)
            
        f = cStringIO.StringIO()
        img.save(f, "PNG")   #save the created image to memory
        size = str(f.tell())
        f.seek(0)    
        logger.debug("Image size is: " + size )
        self.send_images_headers(200, "image\png", ttl, size)
        if downloadImage:
            self.wfile.write(f.read()) # and send it over.          
        f.close()
        
    
    
    
    #--------------------------------------------------------------#
    def do_POST(self):
        logger.info("serving POST")
        if _MultiThreading:
            logger.debug(threading.current_thread())
                
        # this is the method called by the framework... any lower level error
        # should send internal error to the client...
        
        try:
            if "expect" in self.headers:
                if self.headers["expect"] == "100-continue":
                    logger.debug("got expect:100-continue header, sending 100 reply")
                    self.send_headers(100, "text/plain")
                else:
                    logger.warning("got unsupported except request (not 100-continue)")
                    self.send_error(500, 'Internal Error')
            else:
                self.handle_request()
        except IOError:
            #self.send_error(404,'File Not Found: %s' % self.path)
            self.send_error(500,'Internal Error')
    #--------------------------------------------------------------#
    def do_GET(self):
        logger.info("Serving GET")
        
        if _MultiThreading:
            logger.debug(threading.current_thread())
                
        # this is the method called by the framework... any lower level error
        # should send internal error to the client...
        
        try:
            if self.path.find("/images/") <> -1 :
                self.handleImageRequest(self.path,True)
            else:
                self.handle_request()
        except IOError:
            #self.send_error(404,'File Not Found: %s' % self.path)
            self.send_error(500,'Internal Error')
    #--------------------------------------------------------------#
    def do_HEAD(self):
        logger.info("Serving HEAD")
        
        if _MultiThreading:
            logger.debug(threading.current_thread())
                
        # this is the method called by the framework... any lower level error
        # should send internal error to the client...
        
        try:
            #handle the request as usual, but send back only the headers.
            if self.path.find("/images/") <> -1:
                self.handleImageRequest(self.path,False)
            else:
                self.handle_request(False)
        except IOError:
            #self.send_error(404,'File Not Found: %s' % self.path)
            self.send_error(500,'Internal Error')    
    #--------------------------------------------------------------#

def main():
    try:
        hostip = opts.ip
        hostport = int(opts.port)
        inFile = opts.inFile
        
        logger.info("starting server on address " + hostip + " port: " + str(hostport))
        
        if _MultiThreading:
                server=ThreadedServer((hostip, hostport),MyHandler)
                logger.info('started httpserver Multi Threading...')
        else:
                server = HTTPServer((hostip, hostport), MyHandler)
                logger.info('started httpserver...')
        logger.info('BIBO Server Ver.' +  VersionStr)
        
        # loading the input file with queries
        logger.info('loading input file' + inFile)
        biboDataFile = open(inFile)
        MyHandler.biboDict = json.load(biboDataFile)
        biboDataFile.close()
        logger.info('done loading')
        
        print 'BIBO Server Simulator Ver.' + VersionStr
        print "#"
        print "-> hit ^C to terminate"
        print '-> test using a browser: http://' + gethostname() + ':' + str(hostport) + '/cmdc/classification/crid%3A%2F%2Fwww.eventis.nl%2Ftest%2F730.24/classification?expanded=0'

        server.serve_forever()
    except KeyboardInterrupt:
        logger.info('^C received, shutting down server')
        server.socket.close()
    #--------------------------------------------------------------#

if __name__ == '__main__':
    # read the arguments in command-line
    parser = optparse.OptionParser()

    parser.add_option('--ip',
        default = '',
        help='IP of BIBO simulator [default is local machine]',
        type="string"
    )

    parser.add_option('--port',
        default = 9093,
        help='port of BIBO simulator [default is 9091]',
        type="int"
    )    

    parser.add_option('--inFile',
                      default=BIBO_INPUT_FILE,
                      help='Simulator input file [default is "bibodata.py"]',
                      type="string"
                      )
    (opts, args) = parser.parse_args()
    
    main()

