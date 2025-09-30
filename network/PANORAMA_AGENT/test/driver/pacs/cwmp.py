#! /usr/local/bin/python

import logging
from xml.dom.minidom import parseString
from xml.dom import minidom
import os

# acs_http.py's imports
from BaseHTTPServer import BaseHTTPRequestHandler, HTTPServer
import threading, thread
from Queue import Queue
import string
from socket import gethostname, gethostbyname
from time import sleep

#####################################
#### cwmp.py
#####################################

TR069_debug = 0

xml_declare     = """<?xml version="1.0" encoding="UTF-8"?>"""
soap_env_start  = '\t' + """<SOAP-ENV:Envelope xmlns:SOAP-ENV="http://schemas.xmlsoap.org/soap/envelope/" xmlns:SOAP-ENC="http://schemas.xmlsoap.org/soap/encoding/" xmlns:cwmp="urn:dslforum-org:cwmp-1-0" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xmlns:xsd="http://www.w3.org/2001/XMLSchema">"""
soap_env_end    = '\t' + """</SOAP-ENV:Envelope>"""
soap_body_start = '\t\t' + """<SOAP-ENV:Body SOAP-ENV:encodingStyle="http://schemas.xmlsoap.org/soap/encoding/">"""
soap_body_end   = '\t\t' + """</SOAP-ENV:Body>"""
cwmp_start      = xml_declare +  soap_env_start + '\n' + soap_body_start + '\n'
cwmp_end        = soap_body_end + '\n' +  soap_env_end

''' dummy XML doc in order to create nodes '''
doc = minidom.getDOMImplementation().createDocument(None, None, None)

logger = logging.getLogger('TR069')
logger_xml = logging.getLogger('TR069.xml')

def EmptyEnvelope(q):
    logger.debug('>>EmptyEnvelope')
    q.put('')

def InformResponse():
    logger.debug('>>InformResponse')
    data = cwmp_start + '<cwmp:InformResponse><MaxEnvelopes>1</MaxEnvelopes></cwmp:InformResponse>' + cwmp_end
    logger_xml.debug(data)
    logger.debug('length of data is %d' %(len(data)))
    return data

def KDGCommand():
    logger.debug('>>KDGCommand')
    data = cwmp_start + \
           """
              <cwmp:X_KABELDEUTSCHLAND-COM_Command>
                 <Command>NETWORK_BANDWIDTH_MEASUREMENT_TEST_CMD</Command>
                 <CommandData></CommandData>
                 <CommandKey>ABCD</CommandKey>
                 <NotifyComplete>true</NotifyComplete>
              </cwmp:X_KABELDEUTSCHLAND-COM_Command>\n""" + '\n' +\
            cwmp_end
    
    logger_xml.debug(data)
    return data

def GetRPCMethods():
    logger.debug('>>GetRPCMethods')
    data = cwmp_start + \
            """
                <cwmp:GetRPCMethods>
                </cwmp:GetRPCMethods>\n""" + '\n' +\
            cwmp_end
    
    logger_xml.debug(data)
    return data

def GetParameterNames(param_path, next_level):    
    logger.debug('>>GetParameterNames')
    data = cwmp_start + \
            """
                <cwmp:GetParameterNames>
                    <ParameterPath>%s</ParameterPath>
                    <NextLevel>%d</NextLevel>
                </cwmp:GetParameterNames>\n""" % (param_path, next_level) + '\n' +\
            cwmp_end
    
    logger_xml.debug(data)
    return data

def GetParameterAttributes(parameters):
    logger.debug('>>GetParameterAttributes')
    data = cwmp_start+"\n<cwmp:GetParameterAttributes>\n"
    data += createParameterNameList(parameters).toxml('UTF-8')
    data += "\n</cwmp:GetParameterAttributes>\n"+cwmp_end
    
    logger_xml.debug(data)
    return data

def DeleteObject(ObjectName, ParameterKey):
    logger.debug('>>GetParameterAttributes')
    data = cwmp_start+"\n<cwmp:DeleteObject>\n"
    data += "<ObjectName>"+ObjectName+"</ObjectName>\n"
    data += "<ParameterKey>"+ParameterKey+"</ParameterKey>\n"
    data += "</cwmp:DeleteObject>\n"+cwmp_end
    
    logger_xml.debug(data)
    return data

def AddObject(ObjectName, ParameterKey):
    logger.debug('>>GetParameterAttributes')
    data = cwmp_start+"\n<cwmp:AddObject>\n"
    data += "<ObjectName>"+ObjectName+"</ObjectName>\n"
    data += "<ParameterKey>"+ParameterKey+"</ParameterKey>\n"
    data += "</cwmp:AddObject>\n"+cwmp_end
    
    logger_xml.debug(data)
    return data

def SetParameterAttributes(param_list):
    logger.debug('>>SetParameterAttributes')

    cwmp_cmd = ''
    #cwmp_cmd = '<SetParameterAttributesStruct>\n'
    for t in param_list:
        cwmp_cmd = cwmp_cmd + '<SetParameterAttributesStruct>\n'
        cwmp_cmd = cwmp_cmd + \
                   """<Name>%s</Name>\n""" %(t[0])
        cwmp_cmd = cwmp_cmd + \
                   """<NotificationChange>%s</NotificationChange>\n""" %(t[2])
        cwmp_cmd = cwmp_cmd + \
                    """<Notification>%d</Notification>\n""" %(t[1])
        cwmp_cmd = cwmp_cmd + \
                    """<AccessListChange>%s</AccessListChange>\n""" %(t[3])
        cwmp_cmd = cwmp_cmd + '\t' + \
                    """<AccessList/> """ 
        cwmp_cmd = cwmp_cmd + '\n' + '</SetParameterAttributesStruct>\n'

    #cwmp_cmd = cwmp_cmd + '<SetParameterAttributesStruct>\n'
    data = cwmp_start + \
            """
                <SetParameterAttributes>
                    <ParameterList soap:arrayType="SetParameterAttributesStruct[%d]">
                            %s
                    </ParameterList>
                </SetParameterAttributes>""" %(len(param_list), cwmp_cmd) + '\n' +\
            cwmp_end
    
    logger_xml.debug(data)
    return data

def GetParameterValues(parameters):
    logger.debug('>>GetParameterValues')
    data = cwmp_start+"<cwmp:GetParameterValues>\n"
    data += createParameterNameList(parameters).toxml()
    data += "\n</cwmp:GetParameterValues>"+cwmp_end
    
    logger_xml.debug(data)
    return data

def SetParameterValues(param_values):
    logger.debug('>>SetParameterValues')
    data = cwmp_start+"<cwmp:SetParameterValues>\n"
    data += createParameterValueList(param_values).toxml()
    data += "\n</cwmp:SetParameterValues>"+cwmp_end
    logger_xml.debug(data)
    return data

def Reboot(command_key):
    logger.debug('>>Reboot')
    rpc_node = doc.createElement('cwmp:Reboot')
    cmd_key_node = doc.createElement('CommandKey')
    cmd_key_node.appendChild(doc.createTextNode(command_key))
    rpc_node.appendChild(cmd_key_node)
    data = cwmp_start + rpc_node.toxml() + cwmp_end
    logger_xml.debug(data)
    return data

def CustomRpc(node):
    #Sends a custom RPC represented by given XML node
    data = cwmp_start + node.toxml() + cwmp_end
    logger.debug('>>Custom RPC')
    logger_xml.debug(data)
    return data

########################### 
# validators  functions   #
###########################

def validateEmptyEnvelope(data):
    if len(data) == 0:
        logger.debug("Just received an empty envelope")
        return True
    else:
        return False

def validateInformData(data):
    dom = parseString(data)
    if len(dom.getElementsByTagName("cwmp:Inform")) == 1:
        return True
    else:
        return False

def validateFaultEnvelope(data):
    dom = parseString(data)
    if len(dom.getElementsByTagName("SOAP-ENV:Fault")) == 1:
        return True
    else:
        return False

def validateGetRPCMethodsResponse(data):
    dom = parseString(data)
    if len(dom.getElementsByTagName("cwmp:GetRPCMethodsResponse")) == 1:
        return True
    else:
        return False

def validateGetParameterNamesResponse(data):
    dom = parseString(data)
    if len(dom.getElementsByTagName("cwmp:GetParameterNamesResponse")) == 1:
        return True
    else:
        return False

def validateGetParameterValuesResponse(data):
    dom = parseString(data)
    if len(dom.getElementsByTagName("cwmp:GetParameterValuesResponse")) == 1:
        return True
    else:
        return False

def validateSetParameterValuesResponse(data):
    dom = parseString(data)
    if len(dom.getElementsByTagName("cwmp:SetParameterValuesResponse")) == 1:
        return True
    else:
        return False

def validateKDGCommandResponse(data):
    dom = parseString(data)
    if len(dom.getElementsByTagName("cwmp:5.X_KABELDEUTSCHLAND-COM_Command")) == 1:
        return True
    else:
        return False

def validateFaultSetParamEnvelopeCode(data, faultCode):
    if data['SOAP-ENV:Envelope']['SOAP-ENV:Body']['SOAP-ENV:Fault']['detail']['cwmp:Fault']['FaultCode'] != '9003':
        print "Fail: Primary FaultCode != 9003"
        return False
    if isinstance(faultCode, list):
      for i in range(len(faultCode)):
          faultCode_act = data['SOAP-ENV:Envelope']['SOAP-ENV:Body']['SOAP-ENV:Fault']['detail']['cwmp:Fault']['SetParameterValuesFault'][i]['FaultCode']
          if faultCode_act != faultCode[i]:
              print "Fail: SetParameterValuesFault FaultCode = ", faultCode_act, " instead of ", faultCode[i]
              return False
      return True
    else:
      faultCode_act = data['SOAP-ENV:Envelope']['SOAP-ENV:Body']['SOAP-ENV:Fault']['detail']['cwmp:Fault']['SetParameterValuesFault']['FaultCode']
      if faultCode_act == faultCode:
          return True
      else:
          print "Error: SetParameterValuesFault FaultCode = ", faultCode_act, " instead of ", faultCode
          return False
    return True

def createParameterNameList(parameters):
	#returns XML node that represents the provided list of the parameters
    rv = doc.createElement('ParameterNames')
    rv.setAttribute('SOAP-ENC:arrayType', 'string[%d]'%len(parameters))
    for paramName in parameters:
        strNode = doc.createElement('string')
        strNode.appendChild(doc.createTextNode(paramName))
        rv.appendChild(strNode)
    return rv

def createParameterValueList(param_values):
    #Converts the provided (param, value) list into XML node
    rv = doc.createElement('ParameterList')
    rv.setAttribute('SOAP-ENC:arrayType', 'ParameterValueStruct[%d]'%len(param_values))
    for val_struct in param_values:
        struct_node = doc.createElement('ParameterValueStruct')
        ''' Handling Name field '''
        field_node = doc.createElement('Name')
        field_node.appendChild(doc.createTextNode(val_struct[0]))
        struct_node.appendChild(field_node)
        ''' Handling Value field '''
        field_node = doc.createElement('Value')
        field_node.appendChild(doc.createTextNode(val_struct[1]))
        struct_node.appendChild(field_node)
        ''' Attach the struct into the array node '''
        rv.appendChild(struct_node)
    return rv

def validateFaultEnvelopeCode(data, faultCode):
    faultCode_act = data['SOAP-ENV:Envelope']['SOAP-ENV:Body']['SOAP-ENV:Fault']['detail']['cwmp:Fault']['FaultCode']
    if faultCode_act != faultCode:
        return False
    return True

#####################################
### fw_common
#####################################

acs_logger = logging.getLogger('acs')
acs_io_logger = logging.getLogger('acs.io')
cpe_logger = logging.getLogger('cpe')
test_logger = logging.getLogger('test')
transport_logger = logging.getLogger('transport')

root_logger = logging.getLogger()
root_logger.setLevel(logging.DEBUG)

defaultFormatter = logging.Formatter('<%(asctime)s>:<%(name)s>:<%(lineno)d><%(levelname)s>:%(message)s')
_fileHandler = None

def setLogFile(filename):
    global _fileHandler #a global var is referenced from a function
    
    #try:
        #os.mkdir('logs')
    #except:
        #pass
    
    if _fileHandler is not None:
        root_logger.removeHandler(_fileHandler)
    _fileHandler = logging.FileHandler(filename.replace(".","_") + ".txt", 'w')
    _fileHandler.setFormatter(defaultFormatter)
    _fileHandler.setLevel(logging.DEBUG)
    root_logger.addHandler(_fileHandler)

def closeLogFile():
	if _fileHandler is not None:
		root_logger.removeHandler(_fileHandler)
		_fileHandler.close()
    
fw_dbg=os.environ.get('DEBUGGER', False)

#####################################
#### CPE.py
#####################################

class CWMP_Fault(Exception):
    def __init__(self, envelope):
        self.envX = minidom.parseString(envelope)

    def __str__(self):
        return repr('CWMP Fault code:%d string:%s'%(self.code(), self.string()))

    def code(self):
        return int(self.envX.getElementsByTagName('FaultCode')[0].firstChild.data)

    def string(self):
        return self.envX.getElementsByTagName('FaultString')[0].firstChild.data

class CPE:
    #Abstarct representation of STB CPE connection - wrapper for acs_http
    def __init__(self, acs):
        self.acs=acs

    def waitForInform(self, timeout=15, holdResponse=False):
        e = self.acs.get(timeout)
        if validateInformData(e) == False:
            raise Exception('inform msg expected')

        #Parse the content of the Inform
        dom = minidom.parseString(e)
        inform_dic = CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Inform'])[0])
        if not holdResponse:
            self.InformResponse()
        
        return inform_dic

    def InformResponse(self):
        self.acs.put(InformResponse())
        e = self.acs.get()
        validateEmptyEnvelope(e)
        
    def ignoreInform(self, timeout=5):
        e = self.acs.get(timeout)
        if validateInformData(e) == False:
            raise Exception('inform msg expected')

        #Parse the content of the Inform
        dom = minidom.parseString(e)
        inform_dic = CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Inform'])[0])

        self.acs.ignore_post()

        return inform_dic

    def GetRpcMethods(self):
        #Returns the result of GetRpcMethods RPC as string list
        rv = []
        self.acs.put(GetRPCMethods())
        e = self._get_response_env()
        '''
        if validateSchema(len(e), e) == False:
            raise Exception('invalid schema')
        '''
        if validateGetRPCMethodsResponse(e) == False:
            raise Exception('expected GetRPCMethodsResponse msg')
        dom = minidom.parseString(e)
        for method in CPE.getSubNodeList(dom, ['cwmp:GetRPCMethodsResponse', 'MethodList', 'string']):
            rv.append(method.firstChild.data)
        return rv

    def KDGCommand(self):
        #Returns the result of GetRpcMethods RPC as string list
        rv = []
        self.acs.put(KDGCommand())
        resp = self._get_response_env()
        '''
        if validateSchema(len(e), e) == False:
            raise Exception('invalid schema')
        '''
        if validateFaultEnvelope(resp):
            e=Exception(resp, CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Fault'])[0]))
            raise e
        return resp

    def GetParameterNames(self, param, nextLevel):
        '''Returns the results of GetParameterNames RPC

        Parameters:
        param - path to get the names from
        nextLevel - if True returns only the parameters that are direct children of given parameter

        Returns: list of strings
        '''
        rv = []
        self.acs.put(GetParameterNames(param, nextLevel))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        if validateFaultEnvelope(resp):
            e=Exception(resp, CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Fault'])[0]))
            raise e
        for param in CPE.getSubNodeList(dom, ['cwmp:GetParameterNamesResponse', 'ParameterList', 'ParameterInfoStruct']):
            rv.append(CPE.parseStruct(param, ['Name','Writable']))
        return rv

    def GetParameterValues(self, paramList):
        '''Returns the results of GetParameterValues RPC

        Parameters:
        paramList - list of param names. e.g. ['Device.Param1.','Device.Param2.val2']

        Returns list of tuples of the form (name, value)

        Exception is raised if fault is received and the response envelope is parsed into dictionary and attached
        under 'fault' attribute to the exception object
        '''
        rv=[]
        dom=self.XGetParameterValues(paramList)
        for param in CPE.getSubNodeList(dom, ['cwmp:GetParameterValuesResponse', 'ParameterList', 'ParameterValueStruct']):
            rv.append(CPE.parseStruct(param, ['Name','Value']))
        return rv

    def XGetParameterValues(self, paramList):
        '''Returns the results of GetParameterValues RPC

        Parameters:
        paramList - list of param names. e.g. ['Device.Param1.','Device.Param2.val2']

        Returns dom object made of the response

        Exception is raised if fault is received and the response envelope is parsed into dictionary and attached
        under 'fault' attribute to the exception object
        '''
        self.acs.put(GetParameterValues(paramList))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        if validateFaultEnvelope(resp):
            e=Exception(resp, CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Fault'])[0]))
            raise e
        return dom

    def GetParameterValuesFault(self, paramList, faultCode):
        '''Returns 'True' if the fault code is equal to the given faultCode 

        Parameters:
        
        paramList - list of param names. e.g. ['Device.Param1.','Device.Param2.val2']
        faultCode - list of the expected fault-codes

        '''
        self.acs.put(GetParameterValues(paramList))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        env = CPE.node2dict(CPE.getSubNodeList(dom, ['SOAP-ENV:Envelope'])[0])
        return validateFaultEnvelopeCode(env, faultCode)

    def GetParameterNamesFault(self, param, nextLevel, faultCode):
        '''Returns true if GetParameterNames envelope contains the given faultCode

        Parameters:
        param - path to get the names from
        nextLevel - if True returns only the parameters that are direct children of given parameter

        '''
        rv = []
        self.acs.put(GetParameterNames(param, nextLevel))
        env = self._get_response_env()
        #nz - print env
        dom = minidom.parseString(env)
        data = CPE.node2dict(CPE.getSubNodeList(dom, ['SOAP-ENV:Envelope'])[0])
        
        faultCode_act = data['SOAP-ENV:Envelope']['SOAP-ENV:Body']['SOAP-ENV:Fault']['detail']['cwmp:Fault']['FaultCode']
        if faultCode_act == faultCode:
            return True
        else:
            return False

    def SetParameterValues(self, paramValueList):
        '''Returns the results of SetParameterValues RPC

        Parameters:
        paramValueList - list of tuples in the form (param, value)

        Returns the status code of the response

        Exception is raised if fault is received and the response envelope is attached
        as 'resp' attribute
        '''
        self.acs.put(SetParameterValues(paramValueList))
        resp = self._get_response_env()
        if validateFaultEnvelope(resp):
            e=Exception('fault envelope received')
            e.resp = resp
            raise e
        dom = minidom.parseString(resp)
        return CPE.getSubNodeList(dom, ['cwmp:SetParameterValuesResponse', 'Status'])[0].firstChild.data

    def SetParameterValuesFault(self, paramValueList, faultCode):
        '''Returns 'True' if the fault code is equal to the given faultCode 
        Parameters:
        paramValueList - list of tuples in the form (param, value)
        '''
        self.acs.put(SetParameterValues(paramValueList))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        env = CPE.node2dict(CPE.getSubNodeList(dom, ['SOAP-ENV:Envelope'])[0])
        return validateFaultSetParamEnvelopeCode(env, faultCode)
  
    PARAM_NOTIFICATION_OFF=0
    PARAM_NOTIFICATION_PASSIVE=1
    PARAM_NOTIFICATION_ACTIVE=2
        
    def SetParameterNotificationAttrib(self, param, param_notification):
        self.acs.put(SetParameterAttributes([(param, param_notification, 'True', 'False')]))
        resp = self._get_response_env()
        if validateFaultEnvelope(resp):
            raise CWMP_Fault(resp)

    def GetParameterAttributes(self, param):
        self.acs.put(GetParameterAttributes([param]))
        resp = self._get_response_env()
        if validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)

    def GetParameterNotificationAttrib(self, param):
        self.acs.put(GetParameterAttributes([param]))
        resp = self._get_response_env()
        if validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        dom = minidom.parseString(resp)
        return int(CPE.getSubNodeList(dom, ['cwmp:GetParameterAttributesResponse',
                                        'ParameterList',
                                        'ParameterAttributeStruct',
                                        'Notification'])[0].firstChild.data)

    def DeleteObject(self, ObjectName, ParameterKey):
        self.acs.put(DeleteObject(ObjectName, ParameterKey))
        resp = self._get_response_env()
        if validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)

    def AddObject(self, ObjectName, ParameterKey):
        self.acs.put(AddObject(ObjectName, ParameterKey))
        resp = self._get_response_env()
        if validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)

    def resetParamAttributes(self):
        deviceAttr = self.GetParameterAttributes('Device.')
        for paramAttr in deviceAttr.getElementsByTagName('ParameterAttributeStruct'):
            paramName=paramAttr.getElementsByTagName('Name')[0].firstChild.data
            if paramAttr.getElementsByTagName('Notification')[0].firstChild.data != '0':
                cpe_logger.debug('resetting attribs for %s'%paramName)
                self.SetParameterNotificationAttrib(paramName, CPE.PARAM_NOTIFICATION_OFF)

    def close_conn(self):
        '''Sends empty envelopes in order to terminate current CWMP session

        '''
        self.acs.put('')
        self.conn_active = False

    def customRpc(self, node):
        self.acs.put(CustomRpc(node))
        resp = self._get_response_env()
        if validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)

    def _get_response_env(self):
        return self.acs.get(30)

    @staticmethod
    def node2dict(node):
        if node.nodeType == minidom.Node.TEXT_NODE:

            ''' minidom makes text nodes also from line breaks etc.
                therefore must check that this is actually a meaningful node '''
            if node.data.strip() == '':
                return None
            return node.data

        if node.nodeType == minidom.Node.ELEMENT_NODE:
            sub_dict = {}
            for child in node.childNodes:
                tmp = CPE.node2dict(child)
                if tmp is not None:
                    if type(tmp) == unicode:
                        return {node.nodeName: tmp}

                    '''if the key of the returned dict is already inserted
                    into sub_dict it means we are dealing with an array (tah-dah-dah-dahmm)
                    in this case convert the value of the relevant key into list and
                    add the new value '''

                    tmp_key = tmp.keys()[0]
                    if  tmp_key in sub_dict:
                        if type(sub_dict[tmp_key]) != list:
                            sub_dict[tmp_key] = [sub_dict[tmp_key]]
                        sub_dict[tmp_key].append(tmp[tmp_key])
                    else:
                        sub_dict.update(tmp)
            return {node.nodeName: sub_dict}
        return None

    @staticmethod
    def getSubNodeList(elem, path):
        ''' Helper for parsing XML
        '''
        rv = []
        if len(path) == 0:
            rv.append(elem)
        else:
            for sub in elem.getElementsByTagName(path[0]):
                rv += CPE.getSubNodeList(sub, path[1:])
        return rv

    @staticmethod
    def parseStruct(node, schema):
        tmp = len(schema)*[None]
        for field in node.childNodes:
            try:
                i = schema.index(field.nodeName)
                tmp[i] = field.firstChild.data
            except Exception:
                pass
        return tuple(tmp)

#############################################################3
### acs_http.py
#############################################################3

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
