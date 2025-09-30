import pytest
import random
import urllib
from utils import get_schema_path, call_ref_url, make_base_url,\
    make_userprofile_setting_url, validate_json_draft4
from device_utils import make_devices_url
from content_utils import get_schedule_from_cmdc
from channel_utils import reset_favorite_list
from conftest import elk_endpoint
import os



"""
validate userProfile settings with schema
validate userProfile settings with display name
validate userProfile settings with post booking favorite channel
validate userProfile settings with duplicate booking favorite channel
validate userProfile settings with multiple booking favorite channel
validate userProfile settings with delete favorite booking
validate userProfile settings with delete already deleted favorite
validate userProfile settings with multiple deletion favorite channel

validate userProfile settings with invalid url
validate userProfile settings with invalid method 'options'
validate userProfile settings with invalid profile id
validate userProfile settings with invalid method 'options' with favorite channel
validate userProfile settings with booking invalid un-encoded channel id favorite channel
validate userProfile settings with favorite channel booking with empty channel id
validate userProfile settings with delete invalid un-encoded channel id favorite channel
validate userProfile settings with delete favorite channel booking with empty channel id

"""

def setup_module():
    global userprofileschema,userprofileid, deviceurl, displaynamemap, service_list, booked_service
    displaynamemap = {
        0:'Viewer 1',
        1:'Viewer 2',
        2:'Viewer 3',
        3:'Viewer 4'
    }
    
    userprofileid = []
    service_list = []
    booked_service = []
    userprofileschema = get_schema_path('userProfileSettings.json')
    deviceurl = make_devices_url()
    deviceresponse = call_ref_url('get', deviceurl)
    all(userprofileid.append(i['userProfileId']) for i in deviceresponse.json()['devices'])
    if len(userprofileid) == 0:
        return False
    
    ### Get list of services
    for id in get_schedule_from_cmdc([],1).keys():
        service_list.append(id)
    if len(service_list) == 0:
        return False
            

    # Empty favorite list
    reset_favorite_list(userprofileid[0])
    epstruct = {}
    epstruct['endpoint'] = 'userProfiles_userProfileId_settings'
    epstruct['method'] = ['get']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)

def teardown_module(module):
    reset_favorite_list(userprofileid[0])

def get_fevirite_id_list(json_response):
    id_list = []
    for i in json_response:
        id_list.append(i['id'])
    return id_list

@pytest.mark.sanity
@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
class TestUserProfileSettings:
    def test_userProfile_schema(self):
        userprofilesettingurl = make_userprofile_setting_url(userprofileid[0])
        print "profile settings URL: " + str(userprofilesettingurl)
        profileresponse = call_ref_url('get', userprofilesettingurl)
        assert profileresponse.status_code == 200
        
        assert validate_json_draft4(userprofileschema, profileresponse.json())
        
@pytest.mark.skipif(setup_module()==False, reason="setup module failed")    
class TestUserProfileManageFavorites:
    @pytest.mark.sanity
    def test_add_favorite_channel(self):
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[0])))
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        
        userprofile_post_response = call_ref_url('post',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 200
        booked_service.append(service_list[0])
        
        userprofilesettingfavoritgeteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels')
        userprofile_get_response = call_ref_url('get',userprofilesettingfavoritgeteurl)
        assert userprofile_get_response.status_code == 200
        
        get_booked_list = get_fevirite_id_list(userprofile_get_response.json())
        assert str(service_list[0]) in get_booked_list
        
    def test_rebooking_favorite_channel(self):
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[0])))
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        
        userprofile_post_response = call_ref_url('post',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 403
    
    def test_max_add_favorite_channel(self):
        i = 1
        while len(call_ref_url('get', make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels')).json()) < 5:
            userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[i])))
            userprofile_post_response = call_ref_url('post',userprofilesettingfavoritposteurl)
            assert userprofile_post_response.status_code == 200
            booked_service.append(service_list[1])
            i += 1
            
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[i])))
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        
        userprofile_post_response = call_ref_url('post',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 403

    @pytest.mark.sanity    
    def test_delete_favorite_channel(self):
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[0])))
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        
        userprofile_post_response = call_ref_url('delete',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 200
#         booked_service.append(service_list[0])
        
        userprofilesettingfavoritgeteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels')
        userprofile_get_response = call_ref_url('get',userprofilesettingfavoritgeteurl)
        assert userprofile_get_response.status_code == 200
        
        get_booked_list = get_fevirite_id_list(userprofile_get_response.json())
        assert str(service_list[2]) in get_booked_list
    
    def test_redelete_favorite_channel(self):
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[0])))
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        
        userprofile_post_response = call_ref_url('delete',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 404
    
    def test_multiple_add_comma_seperated_favorite_channel(self):
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[0]))) + \
                str(',') + urllib.quote_plus(str(service_list[1]))
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        
        userprofile_post_response = call_ref_url('post',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 404
    
    def test_multiple_delete_comma_seperated_favorite_channel(self):
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[0]))) + \
                str(',') + urllib.quote_plus(str(service_list[1]))
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        
        userprofile_post_response = call_ref_url('delete',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 404   
        
    def test_delete_all_favorite_channel(self):
        
        userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels')
        print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
        userprofile_post_response = call_ref_url('get',userprofilesettingfavoritposteurl)
        assert userprofile_post_response.status_code == 200
        
        for favs in userprofile_post_response.json():
            userprofilesettingfavoritposteurl = make_userprofile_setting_url(userprofileid[0]) + \
                    str('/favoriteChannels') + str('/' + urllib.quote_plus(str(favs['id'])))
            print "profile settings URL: " + str(userprofilesettingfavoritposteurl)
            
            userprofile_post_response = call_ref_url('delete',userprofilesettingfavoritposteurl)
            assert userprofile_post_response.status_code == 200
        
        userprofilesettingfavoritgeteurl = make_userprofile_setting_url(userprofileid[0]) + \
                str('/favoriteChannels')
        userprofile_get_response = call_ref_url('get',userprofilesettingfavoritgeteurl)
        assert userprofile_get_response.status_code == 204
        
@pytest.mark.skipif(setup_module()==False, reason="setup module failed")
class TestUserProfileErrorCode:
    def test_invalid_url_error_404(self):
        userprofilesettingurl = make_base_url()+'/userProfiles/2/setti'
        profileresponse = call_ref_url('get', userprofilesettingurl)
        assert profileresponse.status_code == 404
#         assert profileresponse.json()['errors'] == "The server has not found anything matching the Request-URI"
        
    def test_invalid_method_options_error_405(self):
        userprofilesettingurl = make_userprofile_setting_url(userprofileid[0])
        profileresponse = call_ref_url('options', userprofilesettingurl)
        assert profileresponse.status_code == 405
        assert profileresponse.json()['id'] == "METHOD_NOT_ALLOWED"
#         assert profileresponse.json()['errors'] == "The request method is not supported"
        
    def test_invalid_profileid_error_404(self):
        userprofilesettingurl = make_base_url()+'/userProfiles/8/settings'
        profileresponse = call_ref_url('get', userprofilesettingurl)
        assert profileresponse.status_code == 404
        assert profileresponse.json()['id'] == "RESOURCE_NOT_FOUND"
    
    def test_favorite_channel_invalid_method_options_error_405(self):
        userprofilesettingurl = make_userprofile_setting_url(userprofileid[0]) + \
            str('/favoriteChannels') + str('/' + urllib.quote_plus(str(service_list[0])))
        profileresponse = call_ref_url('options', userprofilesettingurl)
        assert profileresponse.status_code == 405
        assert profileresponse.json()['id'] == "METHOD_NOT_ALLOWED"
    
    def test_favorite_channel_unencoded_id_with_post_error_404(self):
        userprofilesettingurl = make_userprofile_setting_url(userprofileid[0]) + \
            str('/favoriteChannels') + str('/' + str(service_list[0]))
        profileresponse = call_ref_url('post', userprofilesettingurl)
        assert profileresponse.status_code == 404
#         assert profileresponse.json()['errors'] == "The server has not found anything matching the Request-URI"

    def test_favorite_channel_empty_id_with_post_error_404(self):
        userprofilesettingurl = make_userprofile_setting_url(userprofileid[0]) + \
            str('/favoriteChannels') + str('/')
        profileresponse = call_ref_url('post', userprofilesettingurl)
        assert profileresponse.status_code == 404

    def test_favorite_channel_unencoded_id_with_delete_error_404(self):
        userprofilesettingurl = make_userprofile_setting_url(userprofileid[0]) + \
            str('/favoriteChannels') + str('/' + str(service_list[0]))
        profileresponse = call_ref_url('delete', userprofilesettingurl)
        assert profileresponse.status_code == 404

    def test_favorite_channel_empty_id_with_delete_error_404(self):
        userprofilesettingurl = make_userprofile_setting_url(userprofileid[0]) + \
            str('/favoriteChannels') + str('/')
        profileresponse = call_ref_url('delete', userprofilesettingurl)
        assert profileresponse.status_code == 404
