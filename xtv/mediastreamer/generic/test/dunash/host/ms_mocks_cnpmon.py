import ms_dunash_constants

class MsMocksCnpmon(object):

    def CNPMON_RegCnpEventNotify(self, cnpEventListenerCbFn):
        return ms_dunash_constants.constants['SYSTEM_STATUS_OK']
