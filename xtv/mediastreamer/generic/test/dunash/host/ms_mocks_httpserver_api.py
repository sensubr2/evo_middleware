import ms_dunash_constants

class MsMocksHttpServer(object):

    def HTTPSERVER_API_Init(self):
        return ms_dunash_constants.constants['HTTPSERVER_API_STATUS_OK']

    def HTTPSERVER_API_PBAG_Create(self, pbag):
        return ms_dunash_constants.constants['SYSTEM_STATUS_OK']
