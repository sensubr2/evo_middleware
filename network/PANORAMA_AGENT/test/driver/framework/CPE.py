'''
Created on Aug 10, 2010

@author: oyanai
'''

import tr069
#import json
from xml.dom import minidom
from fw_common import cpe_logger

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
    '''Abstarct representation of STB CPE connection - wrapper for acs_http
    '''

    def __init__(self, acs):
        self.acs=acs

    def waitForInform(self, timeout=15, holdResponse=False):
        e = self.acs.get(timeout)
        if tr069.validateInformData(e) == False:
            raise Exception('inform msg expected')

        #Parse the content of the Inform
        dom = minidom.parseString(e)
        inform_dic = CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Inform'])[0])
        if not holdResponse:
            tc = self.InformResponse(timeout)
        if tc is not None:
		    inform_dic=[inform_dic, tc]
        return inform_dic

    def InformResponse(self, timeout=15):
        inform_dic = None
        self.acs.put(tr069.InformResponse())
        e = self.acs.get(timeout)
        validated = tr069.validateEmptyEnvelope(e)        
        if not validated: # we have transfer complete
            dom = minidom.parseString(e)
            inform_dic=CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:TransferComplete'])[0])
            self.acs.put(tr069.TransferCompleteResponse())
            e = self.acs.get(timeout)
        return inform_dic
        
    def ignoreInform(self, timeout=5):
        e = self.acs.get(timeout)
        if tr069.validateInformData(e) == False:
            raise Exception('inform msg expected')

        #Parse the content of the Inform
        dom = minidom.parseString(e)
        inform_dic = CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Inform'])[0])

        self.acs.ignore_post()

        return inform_dic

    def GetRpcMethods(self):
        '''Returns the result of GetRpcMethods RPC as string list

        '''
        rv = []
        self.acs.put(tr069.GetRPCMethods())
        e = self._get_response_env()
        '''
        if tr069.validateSchema(len(e), e) == False:
            raise Exception('invalid schema')
        '''
        if tr069.validateGetRPCMethodsResponse(e) == False:
            raise Exception('expected GetRPCMethodsResponse msg')
        dom = minidom.parseString(e)
        for method in CPE.getSubNodeList(dom, ['cwmp:GetRPCMethodsResponse', 'MethodList', 'string']):
            rv.append(method.firstChild.data)
        return rv

    def KDGCommand(self):
        '''Returns the result of GetRpcMethods RPC as string list

        '''
        rv = []
        self.acs.put(tr069.KDGCommand())
        resp = self._get_response_env()
        '''
        if tr069.validateSchema(len(e), e) == False:
            raise Exception('invalid schema')
        '''
        if tr069.validateFaultEnvelope(resp):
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
        self.acs.put(tr069.GetParameterNames(param, nextLevel))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        if tr069.validateFaultEnvelope(resp):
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
        self.acs.put(tr069.GetParameterValues(paramList))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        if tr069.validateFaultEnvelope(resp):
            e=Exception(resp, CPE.node2dict(CPE.getSubNodeList(dom, ['cwmp:Fault'])[0]))
            raise e
        return dom

    def GetParameterValuesFault(self, paramList, faultCode):
        '''Returns 'True' if the fault code is equal to the given faultCode 

        Parameters:
        
        paramList - list of param names. e.g. ['Device.Param1.','Device.Param2.val2']
        faultCode - list of the expected fault-codes

        '''
        self.acs.put(tr069.GetParameterValues(paramList))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        env = CPE.node2dict(CPE.getSubNodeList(dom, ['SOAP-ENV:Envelope'])[0])
        return tr069.validateFaultEnvelopeCode(env, faultCode)

    def GetParameterNamesFault(self, param, nextLevel, faultCode):
        '''Returns true if GetParameterNames envelope contains the given faultCode

        Parameters:
        param - path to get the names from
        nextLevel - if True returns only the parameters that are direct children of given parameter

        '''
        rv = []
        self.acs.put(tr069.GetParameterNames(param, nextLevel))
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
        self.acs.put(tr069.SetParameterValues(paramValueList))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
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
        self.acs.put(tr069.SetParameterValues(paramValueList))
        resp = self._get_response_env()
        dom = minidom.parseString(resp)
        env = CPE.node2dict(CPE.getSubNodeList(dom, ['SOAP-ENV:Envelope'])[0])
        return tr069.validateFaultSetParamEnvelopeCode(env, faultCode)
  
    PARAM_NOTIFICATION_OFF=0
    PARAM_NOTIFICATION_PASSIVE=1
    PARAM_NOTIFICATION_ACTIVE=2
        
    def SetParameterNotificationAttrib(self, param, param_notification):
        self.acs.put(tr069.SetParameterAttributes([(param, param_notification, 'True', 'False')]))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
            raise CWMP_Fault(resp)

    def GetParameterAttributes(self, param):
        self.acs.put(tr069.GetParameterAttributes([param]))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)
#        return int(CPE.getSubNodeList(dom, ['cwmp:GetParameterAttributesResponse',
#                                        'ParameterList',
#                                        'ParameterAttributeStruct',
#                                        'Notification'])[0].firstChild.data)

    def GetParameterNotificationAttrib(self, param):
        self.acs.put(tr069.GetParameterAttributes([param]))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        dom = minidom.parseString(resp)
        return int(CPE.getSubNodeList(dom, ['cwmp:GetParameterAttributesResponse',
                                        'ParameterList',
                                        'ParameterAttributeStruct',
                                        'Notification'])[0].firstChild.data)

    def DeleteObject(self, ObjectName, ParameterKey):
        self.acs.put(tr069.DeleteObject(ObjectName, ParameterKey))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)

    def AddObject(self, ObjectName, ParameterKey):
        self.acs.put(tr069.AddObject(ObjectName, ParameterKey))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)

    def Upload(self, CommandKey, FileType, URL, Username="", Password="", DelaySeconds=0):
        self.empty_session=False
        self.acs.put(tr069.Upload(CommandKey, FileType, URL, Username, Password, DelaySeconds))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
            raise Exception('fault envelope received')
        return minidom.parseString(resp)

    def Download(self, CommandKey, FileType, URL, Username="", Password="", DelaySeconds=0 ,FileSize=0, TargetFileName=""):
        self.empty_session=False
        self.acs.put(tr069.Download(CommandKey, FileType, URL, Username, Password, DelaySeconds, FileSize, TargetFileName))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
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
        self.acs.put(tr069.CustomRpc(node))
        resp = self._get_response_env()
        if tr069.validateFaultEnvelope(resp):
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

