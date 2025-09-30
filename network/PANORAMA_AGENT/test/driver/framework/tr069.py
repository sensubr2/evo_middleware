
import logging
from xml.dom.minidom import parseString
from xml.dom import minidom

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

def TransferCompleteResponse():
    data = cwmp_start + '<cwmp:TransferCompleteResponse></cwmp:TransferCompleteResponse>' + cwmp_end
    return data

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

def Upload(CommandKey, FileType, URL, Username, Password, DelaySeconds):
    data = cwmp_start+"\n<cwmp:Upload>\n"
    data += "<CommandKey>"+CommandKey+"</CommandKey>\n"
    data += "<FileType>"+FileType+"</FileType>\n"
    data += "<URL>"+URL+"</URL>\n"
    data += "<Username>"+Username+"</Username>\n"
    data += "<Password>"+Password+"</Password>\n"
    data += "<DelaySeconds>"+str(DelaySeconds)+"</DelaySeconds>\n"
    data += "</cwmp:Upload>\n"+cwmp_end
    return data

def Download(CommandKey, FileType, URL, Username, Password, DelaySeconds, FileSize, TargetFileName):
    data = cwmp_start+"\n<cwmp:Download>\n"
    data += "<CommandKey>"+CommandKey+"</CommandKey>\n"
    data += "<FileType>"+FileType+"</FileType>\n"
    data += "<URL>"+URL+"</URL>\n"
    data += "<Username>"+Username+"</Username>\n"
    data += "<Password>"+Password+"</Password>\n"
    data += "<FileSize>"+str(FileSize)+"</FileSize>\n"
    data += "<TargetFileName>"+TargetFileName+"</TargetFileName>\n"
    data += "<DelaySeconds>"+str(DelaySeconds)+"</DelaySeconds>\n"
    data += "<SuccessURL></SuccessURL>\n"
    data += "<FailureURL></FailureURL>\n"
    data += "</cwmp:Download>\n"+cwmp_end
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
    '''Sends a custom RPC represented by given XML node
    '''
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
    '''returns XML node that represents the provided list of the parameters

    '''
    rv = doc.createElement('ParameterNames')
    rv.setAttribute('SOAP-ENC:arrayType', 'string[%d]'%len(parameters))
    for paramName in parameters:
        strNode = doc.createElement('string')
        strNode.appendChild(doc.createTextNode(paramName))
        rv.appendChild(strNode)
    return rv

def createParameterValueList(param_values):
    '''Converts the provided (param, value) list into XML node

    '''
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
