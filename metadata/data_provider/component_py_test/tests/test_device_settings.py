import pytest
from utils import *
from conftest import ref_version, file_dir
from device_utils import *
from playback_utils import *
from conftest import opts as config

def setup_module(module):
    """ setup any state specific to the execution of the given module."""
    print "\n\nThis is module level setup ..."
    global device_Id, url, settings_url, settings_fti_url, settings_videoresolution_url, settings_videoaspectratio_url, settings_videooutput_url
    global settings_networks_url, settings_tuner_url
    global settings_lnb_url, videoTvFormat_16x9, videoTvFormat_4x3
    global settings_videotvformat_url, userProfiles_settings_url, videoResolution, videoOutput, videoAspectRatio, subtitleLanguage, transportstreamtypes
    global settings_displayname_url, existing_stb_display_name, test_stb_display_name, test_stb_display_name_spl_chars, settings_tuneto_broadcastentrypoint_url
    videoResolution = [
        "1080p",
        "1080i",
        "720p",
        "576p",
        "576i",
        "tv_preferred"]
    videoOutput = "hdmi"
    videoAspectRatio = ["16x9","4x3"]
    videoTvFormat_16x9 = [
        "cut_top_and_bottom",
        "pillar_box",
        "full_screen"]
    videoTvFormat_4x3 = [
        "pan_scan",
        "letter_box",
        "full_screen"]
    subtitleLanguage = ['ara', 'eng', 'dan', 'dut', 'ita', 'fin', 'nor', 'swe']
    transportstreamtypes = [
        "none",
        "satellite_dvb_s",
        "satellite_dvb_s2",
        "cable_annex_a",
        "cable_annex_b",
        "cable_annex_c",
        "cable_annex_d",
        "cable_analog",
        "cable_dvb_c2",
        "terrestrial_dvb_t",
        "terrestrial_analog",
        "terrestrial_dvb_t2",
        "terrestrial_isdb_t",
        "terrestrial_atsc"
      ]
    device_Id = get_STB_deviceId()
    if device_Id is None:
        return False
    url = make_devices_url()
    settings_url = make_device_settings_url(device_Id)
    settings_fti_url = settings_url + '/ftiSetupDone'
    settings_lnb_url = settings_url + '/LNBs'
    settings_tuner_url = settings_url + '/tuners'
    settings_tuneto_broadcastentrypoint_url = settings_url + '/tuneToBroadcastEntryPoint'
    settings_networks_url = settings_url + '/broadcastNetworks'
    settings_videoresolution_url = settings_url + '/videoResolution'
    settings_videoaspectratio_url = settings_url + '/videoAspectRatio'
    settings_videooutput_url = settings_url + '/videoOutput'
    settings_videotvformat_url = settings_url + '/videoTvFormat'
    settings_displayname_url = settings_url + '/displayName'
    existing_stb_display_name = config['stb']['box_name'];
    test_stb_display_name = "STB_EVO_PY";
    test_stb_display_name_spl_chars = "STB_PY_?!,_123"
    profileid = 0
    userProfiles_settings_url = make_userprofile_setting_url(profileid)


def teardown_module(module):
    """ teardown any state that was previously setup with a setup_module
    method.
    """
    data = [
            {
                "lnbType": "universal",
                "polarisationMode": "voltage",
                "loFrequency": 10000,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC A",
                "satCRNumber": 0
            }
        ]
    response = call_ref_url("put", settings_lnb_url, data)
    assert response.status_code == 200

    body = {"displayName": existing_stb_display_name }
    response = call_ref_url('patch', settings_url, body)
    assert response.status_code == 200

    print "\n\nThis is module level teardown ..."


class Test_device_Settings:

    def test_settings_schema(self):
        """
        Testing Schema validation
        """
        response = call_ref_url('get', settings_url)
        assert response.status_code == 200
        assert validate_json_draft4(
            get_schema_path("deviceSettings.json"),
            response.json())

        response = call_ref_url('get', settings_networks_url)
        assert response.status_code == 200
        assert validate_json_draft4(
            get_schema_path("broadcastNetworks.json"),
            response.json())

    def test_settings(self):
        """
            Testing the response of devices/device_id/settings
        """
        response = call_ref_url('get', settings_url)
        assert response.status_code == 200
        assert response.json()['ftiSetupDone'] in [True, False]

        assert response.json()['displayName'] == existing_stb_display_name

        body = {"displayName": test_stb_display_name_spl_chars}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get', settings_url)
        assert response.status_code == 200
        assert response.json()['displayName'] == test_stb_display_name_spl_chars

        body = {"displayName": test_stb_display_name}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get', settings_url)
        assert response.status_code == 200
        assert response.json()['displayName'] == test_stb_display_name

        '''
        assert response.json()['videoResolution'] in videoResolution
        body = {"videoOutput": "hdmi"}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get', settings_url)
        assert response.status_code == 200
        assert response.json()['videoOutput'] == "hdmi"
        assert response.json()['videoAspectRatio'] in videoAspectRatio
        assert response.json()['videoTvFormat'] in videoTvFormat_16x9 or response.json()['videoTvFormat'] in videoTvFormat_4x3
        '''
        for obj in response.json()['LNBs']:
            assert obj["polarisationMode"] in [
                "none", "voltage", "pulse", "current"]
            assert obj["westEastFlag"] in ["east", "west"]
            assert obj["diSEqCPort"] in [
                "DiSEqC A", "DiSEqC B", "DiSEqC C", "DiSEqC D", "None"]
            assert obj["lnbType"] in [
                "universal", "north", "south", "vh", "cband"]
            assert obj["invertModulation"] in [True, False]
            if obj["lnbType"] == "universal":
                assert 9750 <= obj["loFrequency"] <= 10600
                assert 9750 <= obj["hiFrequency"] <= 10600
            elif obj["lnbType"] == "vh":
                assert 9750 <= obj["loFrequency"] <= 10600
                assert 9750 <= obj["hiFrequency"] <= 10600
                assert obj["loFrequency"] == obj["hiFrequency"]
            elif obj["lnbType"] == "cband":
                assert obj["loFrequency"] == 5150
                assert obj["hiFrequency"] == 5150
                assert obj["loFrequency"] == obj["hiFrequency"]

        for obj in response.json()['tuners']:
            assert obj["id"] is not None
            assert obj["tunerType"] in [
                "none", "satellite", "cable", "terrestrial"]
            assert obj["lockStatus"] in [
                "locked", "not locked", "not configured"]

        '''
        for videoresolution in videoResolution:
            body = {"videoResolution": videoresolution}
            response = call_ref_url('patch', settings_url, body)
            assert response.status_code == 200
            time.sleep(2)
            response = call_ref_url('get', settings_url)
            assert response.status_code == 200
            assert response.json()["videoResolution"] == videoresolution

        body = {"videoOutput": "hdmi"}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url('get', settings_url)
        assert response.status_code == 200
        assert response.json()["videoOutput"] == "hdmi"

        for videoaspectratio in videoAspectRatio:
            body = {"videoAspectRatio": videoaspectratio}
            response = call_ref_url('patch', settings_url, body)
            assert response.status_code == 200
            time.sleep(2)
            response = call_ref_url('get', settings_url)
            assert response.status_code == 200
            assert response.json()["videoAspectRatio"] == videoaspectratio
            if response.json()["videoAspectRatio"] == "16x9":
                for videotvformat_16x9 in videoTvFormat_16x9:
                    body = {"videoTvFormat": videotvformat_16x9}
                    response = call_ref_url('patch', settings_url, body)
                    assert response.status_code == 200
                    time.sleep(2)
                    response = call_ref_url('get', settings_url)
                    assert response.status_code == 200
                    assert response.json()["videoTvFormat"] == videotvformat_16x9
            if response.json()["videoAspectRatio"] == "4x3":
                for videotvformat_4x3 in videoTvFormat_4x3:
                    body = {"videoTvFormat": videotvformat_4x3}
                    response = call_ref_url('patch', settings_url, body)
                    assert response.status_code == 200
                    time.sleep(2)
                    response = call_ref_url('get', settings_url)
                    assert response.status_code == 200
                    assert response.json()["videoTvFormat"] == videotvformat_4x3
            '''


    def test_settings_name(self):
        """
        Testing the response of devices/device_id/settings/ftiSetupDone
        """
        response = call_ref_url('get', settings_fti_url)
        assert response.status_code == 200
        assert response.json()['ftiSetupDone'] in [True, False]

        response = call_ref_url('get', settings_displayname_url)
        assert response.status_code == 200
        assert response.json()['displayName'] == test_stb_display_name

        '''
        response = call_ref_url('get', settings_videoresolution_url)
        assert response.status_code == 200
        assert response.json()['videoResolution'] in videoResolution

        response = call_ref_url('get', settings_videoaspectratio_url)
        assert response.status_code == 200
        assert response.json()['videoAspectRatio'] in videoAspectRatio

        response = call_ref_url('get', settings_videooutput_url)
        assert response.status_code == 200
        assert response.json()['videoOutput'] in videoOutput

        response = call_ref_url('get', settings_videotvformat_url)
        assert response.status_code == 200
        assert response.json()['videoTvFormat'] in videoTvFormat_16x9 or response.json()['videoTvFormat'] in videoTvFormat_4x3
        '''
        data = [
            {
                "lnbType": "universal",
                "polarisationMode": "voltage",
                "loFrequency": 9750,
                "hiFrequency": 10600,
                "diSEqCPort": "DiSEqC A",
                "satCRNumber": 0
            }
        ]
        response = call_ref_url("put", settings_lnb_url, data)
        assert response.status_code == 200
        response = call_ref_url("get", settings_lnb_url)
        assert response.status_code == 200
        obj = response.json()['LNBs'][0]
        assert obj["lnbType"] == "universal"
        assert obj["polarisationMode"] == "voltage"
        assert obj["loFrequency"] == 9750
        assert obj["hiFrequency"] == 10600
        assert obj["diSEqCPort"] == "DiSEqC A"
        assert obj["satCRNumber"] == 0

        data = [
            {
                "lnbType": "universal",
                "polarisationMode": "voltage",
                "loFrequency": 9750,
                "hiFrequency": 10600,
                "diSEqCPort": "DiSEqC A",
                "satCRNumber": 0
            },
            {
                "lnbType": "vh",
                "polarisationMode": "voltage",
                "loFrequency": 10000,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC B",
                "satCRNumber": 0
            },
            {
                "lnbType": "universal",
                "polarisationMode": "voltage",
                "loFrequency": 9750,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC D",
                "satCRNumber": 0
            },
            {
                "lnbType": "vh",
                "polarisationMode": "voltage",
                "loFrequency": 10000,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC C",
                "satCRNumber": 0
            }
        ]
        response = call_ref_url("put", settings_lnb_url, data)
        assert response.status_code == 200
        response = call_ref_url('get', settings_lnb_url)
        assert response.status_code == 200
        for obj in response.json()['LNBs']:
            print "polarisationmode:", obj['polarisationMode']
            assert obj["polarisationMode"] in [
                "none", "voltage", "pulse", "current"]
            assert obj["westEastFlag"] in ["east", "west"]
            assert obj["diSEqCPort"] in [
                "DiSEqC A", "DiSEqC B", "DiSEqC C", "DiSEqC D", "None"]
            assert obj["satCRNumber"] == 0
            assert obj["lnbType"] in [
                "universal", "north", "south", "vh", "cband"]
            assert obj["invertModulation"] in [True, False]
            if obj["lnbType"] == "universal":
                assert 9750 <= obj["loFrequency"] <= 10600
                assert 9750 <= obj["hiFrequency"] <= 10600
            elif obj["lnbType"] == "vh":
                assert 9750 <= obj["loFrequency"] <= 10600
                assert 9750 <= obj["hiFrequency"] <= 10600
                assert obj["loFrequency"] == obj["hiFrequency"]

    def test_devices_fti(self):
        """
        Testing the response of devices for ftiSetupDone
        """
        response = call_ref_url('get', url)
        assert response.status_code == 200
        for obj in response.json()["devices"]:
            assert obj["settings"]["ftiSetupDone"] in [True, False]

    def test_devices_tuner_network(self):
        """
        Testing the response of devices for tuners & tunerId
        """

        response = call_ref_url('get', settings_tuner_url)
        assert response.status_code == 200
        for obj in response.json()['tuners']:
            assert obj["id"] is not None
            assert obj["tunerType"] in [
                "none", "satellite", "cable", "terrestrial"]
            assert obj["lockStatus"] in [
                "locked", "not locked", "not configured"]
            tuner_tunerId_url = settings_tuner_url + "/tuner" + obj["id"]
            response = call_ref_url('get', tuner_tunerId_url)
            assert response.status_code == 200
            assert response.json()["id"] is not None
            assert response.json()["tunerType"] in [
                "none", "satellite", "cable", "terrestrial"]
            assert response.json()["lockStatus"] in [
                "locked", "not locked", "not configured"]
            if obj["lockStatus"] == "locked":
                assert 0 <= obj["signalStatus"]["signalStrength"] >= 255
                assert 0 <= obj["signalStatus"]["signalQuality"] >= 255
                assert obj["signalStatus"]["bitErrorRate"] is not None
        
        data = {
                "transportStreamType" : "satellite_dvb_s",
                "entryPointName" : "10834-V-S2-27",
                "tsDeliveryParameters": 
                {
                "modulationType": "qpsk",
                "modulationSystem": "dvb_s",
                "frequency": 18895872,
                "symbolRate":3145728,
                "polarisation":"horizontal",
                "westEastFlag": "west",
                "orbitalPosition": 112,
                "rollOfFactor": "roll_of_0_35",
                "fecInnerRate": "fec_inner_7_8",
                "name" : "10834-V-S2-27"
                }
                }
        response = call_ref_url("put", settings_tuneto_broadcastentrypoint_url, data)
        assert response.status_code == 200
        response = call_ref_url('get', settings_tuner_url)
        assert response.status_code == 200

        for obj in response.json()['tuners']:
            if obj["lockStatus"] == "locked":
                assert 0 <= obj["signalStatus"]["signalStrength"] <= 255
                assert 0 <= obj["signalStatus"]["signalQuality"] <= 255
                assert obj["signalStatus"]["bitErrorRate"] is not None
        

        response = call_ref_url('get', settings_networks_url)
        assert response.status_code == 200
        for obj in response.json()['broadcastNetworks']:
            if obj["id"] == 1:
                networkId_url = settings_networks_url + "/" + str(obj["id"]) + "/broadcastEntryPoints"
                response = call_ref_url('get', networkId_url)
                assert response.status_code == 200
                assert validate_json_draft4(
                get_schema_path("broadcastEntryPoints.json"),response.json())

            else:
                assert obj["id"] is not None
                assert obj["name"] is not None



    def test_to_check_errorID405(self):
        """
        Description: Validate 405 error id when unsupported method is requested
        """
        response = call_ref_url("put", settings_url)
        assert response.status_code == 405
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        response = call_ref_url("post", settings_url)
        assert response.status_code == 405
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        response = call_ref_url("delete", settings_url)
        assert response.status_code == 405
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        response = call_ref_url("put", settings_fti_url)
        assert response.status_code == 405
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        response = call_ref_url("post", settings_fti_url)
        assert response.status_code == 405
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

        response = call_ref_url("delete", settings_fti_url)
        assert response.status_code == 405
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "METHOD_NOT_ALLOWED"

    def test_to_check_errorResponse404_wrongURL(self):
        """
        Description: Validate 404 error response when bad syntax is passed
        """

        response = call_ref_url("get", settings_url + '!!')
        assert response.status_code == 404
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "RESOURCE_NOT_FOUND"

        response = call_ref_url("get", settings_fti_url + '!!')
        assert response.status_code == 404
        assert response.json()[
            'id'] is not None, "ERROR: Error ID is not created"
        assert response.json()['id'] == "RESOURCE_NOT_FOUND"

        wrong_networkId_url = settings_networks_url + "xyz" + "/broadcastEntryPoints"
        response = call_ref_url('get', wrong_networkId_url)
        assert response.status_code == 404

        wrong_tuner_tunerId_url = settings_tuner_url + "/" + "xyz"
        response = call_ref_url('get', wrong_tuner_tunerId_url)
        assert response.status_code == 404


    def test_to_check_errorResponse400_wrongPayload(self):
        """
        Description: Validate 400 error response when bad syntax is passed
        """
        '''
        body = {"videoResolution": 'xyz'}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 400

        body = {"videoOutput": 'xyz'}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 400

        body = {"videoAspectRatio": 'xyz'}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 400

        body = {"videoTvFormat": 'xyz'}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 400
        '''

        body = {"display_Name": 'xyz'}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 400

        '''
        display name has size limitition of 32 bytes only
        '''
        body = {"displayName": '12345678901234567890123456789012345'}
        response = call_ref_url('patch', settings_url, body)
        assert response.status_code == 400

        data = [
            {
                "lnbType": "universal",
                "polarisationMode": "voltage",
                "loFrequency": 9750,
                "hiFrequency": 10600,
                "diSEqCPort": "DiSEqC B",
                "satCRNumber": 0
            },
            {
                "lnbType": "vh",
                "polarisationMode": "voltage",
                "loFrequency": 10000,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC A",
                "satCRNumber": 0
            },
            {
                "lnbType": "universal",
                "polarisationMode": "voltage",
                "loFrequency": 9750,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC C",
                "satCRNumber": 0
            },
            {
                "lnbType": "vh",
                "polarisationMode": "voltage",
                "loFrequency": 10000,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC D",
                "satCRNumber": 0
            },
            {
                "lnbType": "vh",
                "polarisationMode": "voltage",
                "loFrequency": 10000,
                "hiFrequency": 10000,
                "diSEqCPort": "DiSEqC D",
                "satCRNumber": 0
            }
        ]
        response = call_ref_url("put", settings_lnb_url, data)
        assert response.status_code == 400
        data = [
            {
                "lnbType": "XYZ",
                "polarisationMode": "volta",
                "loFrequency": 9750,
                "hiFrequency": 10600,
                "diSEqCPort": "DiSEqC X",
                "satCRNumber": 0
            }
        ]
        response = call_ref_url("put", settings_lnb_url, data)
        assert response.status_code == 400


class Test_userProfiles_Settings:

    def test_userProfiles_settings_schema(self):
        """
        Testing Schema validation
        """
        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        assert validate_json_draft4(
            get_schema_path("userProfileSettings.json"),
            response.json())

    def test_userProfiles_settings(self):

        body = {"presentSubtitles": True}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["presentSubtitles"] == True
        time.sleep(1)

        body = {"presentSubtitles": False}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["presentSubtitles"] == False

        body = {"subtitles": True}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["subtitles"] == True
        time.sleep(1)

        body = {"subtitles": False}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["subtitles"] == False
        response.json()["subtitleLanguage"] in subtitleLanguage

        body = {"subtitleLanguage": "eng"}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["subtitleLanguage"] == 'eng'

        body = {"subtitleLanguage": "dan"}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["subtitleLanguage"] == 'dan'
        response.json()["uiLanguage"] in ['ara', 'eng']

        body = {"uiLanguage": "ara"}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["uiLanguage"] == 'ara'

        body = {"uiLanguage": "eng"}
        response = call_ref_url('patch', userProfiles_settings_url, body)
        assert response.status_code == 200
        time.sleep(2)

        response = call_ref_url('get', userProfiles_settings_url)
        assert response.status_code == 200
        response.json()["uiLanguage"] == 'eng'



def test_to_check_errorID400():
    """
    Description: Validate 405 error id when wrong payload is sent
    """
    body = {"uiLanguage": "xyz"}
    response = call_ref_url('patch', userProfiles_settings_url, body)
    assert response.status_code == 400

    body = {"presentSubtitles": "xyz"}
    response = call_ref_url('patch', userProfiles_settings_url, body)
    assert response.status_code == 400


def test_to_check_errorID405():
    """
    Description: Validate 405 error id when unsupported method is requested
    """
    response = call_ref_url("put", userProfiles_settings_url)
    assert response.status_code == 405
    assert response.json()[
        'id'] is not None, "ERROR: Error ID is not created"
    assert response.json()['id'] == "METHOD_NOT_ALLOWED"

    response = call_ref_url("post", userProfiles_settings_url)
    assert response.status_code == 405
    assert response.json()[
        'id'] is not None, "ERROR: Error ID is not created"
    assert response.json()['id'] == "METHOD_NOT_ALLOWED"

    response = call_ref_url("delete", userProfiles_settings_url)
    assert response.status_code == 405
    assert response.json()[
        'id'] is not None, "ERROR: Error ID is not created"
    assert response.json()['id'] == "METHOD_NOT_ALLOWED"


def test_to_check_errorResponse404_wrongURL():
    """
    Description: Validate 404 error response when bad syntax is passed
    """

    response = call_ref_url("get", userProfiles_settings_url + '!!')
    assert response.status_code == 404
    assert response.json()[
        'id'] is not None, "ERROR: Error ID is not created"
    assert response.json()['id'] == "RESOURCE_NOT_FOUND"
