# import ms_dunash_constants

# class MsMocksSystemconfig(object):

#     def SYSTEMCONFIG_OpenFile(self, filename , handle):
#         return ms_dunash_constants.constants['SYSTEM_STATUS_OK']
    
#     def SYSTEMCONFIG_CloseFile(self, handle):
#         return ms_dunash_constants.constants['SYSTEM_STATUS_OK']



#======================================================================================================#

from ms_dunash_constants import constants
import logging
import ConfigParser
from itertools import count
class const:
    pass

for k,v in constants.items():
    setattr(const, k, v)

class MsMocksSystemconfig(object):

    _handle_counter = count(10)

    def __init__(self):
        self._configstore = {}
        self._handles = {}

    def map_config_file(self, filename, config_parser):
        '''map the given filename to the given config_parser (an initialized
        ConfigParser instance).
        '''
        self._configstore[filename] = config_parser

    # mocked APIs

    def MOCK_SYSTEMCONFIG_OpenFile(self, filename):

        # add try block
        handle = self._handle_counter.next()
        self._handles[handle] = ConfigParser.ConfigParser()
        self._handles[handle].read(filename)
        return (const.SYSTEMCONFIG_STATUS_OK, {'handle':handle})
        


    def MOCK_SYSTEMCONFIG_CloseFile(self, handle):
        if not self._handles.has_key(handle):
            logging.warn("no open file with handle '%d'\n" % handle)
            return const.SYSTEMCONFIG_STATUS_CLOSE_FAILED, {}
        self._handles.pop(handle)
        return const.SYSTEMCONFIG_STATUS_OK

    def MOCK_SYSTEMCONFIG_GetIntegerValue(self, handle, section, keyword):
        if not self._handles.has_key(handle):
            raise RuntimError("no open file with handle '%d'" % handle)
            return (const.SYSTEMCONFIG_STATUS_READ_FAILED, {'value':'!IGNORE'})
        try:
            value = self._handles[handle].getint(section, keyword)
        except ConfigParser.NoOptionError, e:
            logging.warn(e)
            logging.warn("\n")
            return (const.SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, {'value':'!IGNORE'})
        except ValueError, e:
            logging.warn(e)
            logging.warn("\n")
            return (const.SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID, {'value':'!IGNORE'})
        else:
            return (const.SYSTEMCONFIG_STATUS_OK, {'value':value})

    def MOCK_SYSTEMCONFIG_GetStringValue(self, handle, section, keyword, max_buffer_len):
        failure = {'buffer':'!IGNORE', 'buffer_len':'!IGNORE'}
        if not self._handles.has_key(handle):
            logging.debug("MOCK_SYSTEMCONFIG no open file with handle '%d'", handle)
            raise RuntimError("no open file with handle '%d'" % handle)
            return (const.SYSTEMCONFIG_STATUS_READ_FAILED, failure)
        try:
            buffer = self._handles[handle].get(section, keyword)
            if len(buffer) > max_buffer_len:
                logging.warn("truncating buffer of [%s]:%s (max buffer: %d, actual length: %d)\n",section, keyword, max_buffer_len, len(buffer))
                buffer = buffer[:max_buffer_len]
            buffer_len = len(buffer)
        except ConfigParser.NoOptionError, e:
            logging.debug("MOCK_SYSTEMCONFIG keyword %s not found ", keyword)
            logging.warn(e)
            logging.warn("\n")
            return (const.SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, failure)
        else:
            return (const.SYSTEMCONFIG_STATUS_OK, {'buffer':buffer, 'buffer_len':buffer_len})
        

    def MOCK_SYSTEMCONFIG_GetBooleanValue(self, handle, section, keyword):
        if not self._handles.has_key(handle):
            raise RuntimError("no open file with handle '%d'" % handle)
            return (const.SYSTEMCONFIG_STATUS_READ_FAILED, {'value':'!IGNORE'})
        try:
            value = self._handles[handle].get(section, keyword)
        except ConfigParser.NoOptionError, e:
            logging.warn(e)
            logging.warn("\n")
            return (const.SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND, {'value':'!IGNORE'})
        else:
            if (value == 'True'):
                bool_value = True
            elif (value == 'False'):
                bool_value = False
            else:
                return (const.SYSTEMCONFIG_STATUS_KEY_TYPE_INVALID, {'value':'!IGNORE'})
            return (const.SYSTEMCONFIG_STATUS_OK, {'value':bool_value})


