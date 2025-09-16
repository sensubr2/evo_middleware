#! /bin/sh

# Run all RCM tests from command line. 
# The script may receive a project name as its first parameter in order to perform
# project specific tests. Usage of this parameter is optional.
# Caller must setW the build root of the tested tree.

# Set global variables
./setw.bat
TESTS_DIR=w:/NSNP/nds/xtvser/rcm/test/labrat/rcm_tests/Good_tests

BUILD_TYPE=$1
PROJECT=$2
MODE=$3

LIVE_GUARANTEED=

if [ "$PROJECT" = "sky_plus_dualtv" ] ; then
		LIVE_GUARANTEED=1
fi

if [ "$PROJECT" = "foxtel_iq2_4sr" ] ; then
		LIVE_GUARANTEED="1"
fi

# Common tests 
TEST_NAMES=""

# Tests when live is not guarnteed (foxtel_iq2_4sr and dualTv should skip sthose tests)
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_cancel_live.lrs "
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_cancel_rec2.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_cancel_rec2_record_another_one.lrs"
#TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_conflict_notification_sent.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/booking_conflict_3_future_recs.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/3sr_internal_preemption.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_destroy_live_before_release_handle.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_destroyOldLive_ReleaseHandle_CreateNewLive.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_destroyOldLive_createNew_releaseHandle.lrs"

TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_releaseHandle_before_destroy_live.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_releaseHandle_createNewLive_destroy_old.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_releaseHandle_before_destroy_live_tune2recording.lrs"

TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_cancel_live_GetTuneOptions_before_recording_was_assigned.lrs"


TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/channel_change_conflict_with_future.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/channel_change_conflict_with_future_dont_look_ahead.lrs"

TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/simple_channel_change_conflict.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/simple_channel_change_conflict_dont_look_ahead.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/simple_channel_change_conflict_queryTuneOption.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/7_cc_clashes.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/2sr_same_service_with_live_and_rb.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/GetTuneOptions_empty_tuners.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/BTB_2SR_CheckGetTuneOptions.lrs"
# There no need to check this since teh fix remove the unnecessary XRCM_RegisterResolver that Anna added */
#TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/dic_user_del_2_resolvers_exist.lrs"

TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/SKIT_ForceTune_SpecificTuner_while_2sr.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/SKIT_2b2b_4_affectingjobs.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_withRB_cancel_rec2.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_where_LP_exists.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_cancel_live_after_conflict_situation_ended.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_cancel_live_after_conflict_situation_ended.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_where_LP_exists.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/1mb_withRB_cancel_rec2.lrs"

if [ "$LIVE_GUARANTEED" = "1" ] ; then
	TEST_NAMES=""		
fi

TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/2sr_plus_live_no_conflict.lrs"

TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/booking_conflict_3_future_recs_change_start_time_send_resolved_notification.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/booking_conflict_numerous_future_recs_overbooked.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/create_assign_2_rec_jobs.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/create_assign_rec_job.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/disk_imm_conf_automatic_resolution.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/disk_imm_conf_user_del.lrs"

TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/reminder_booking_conflict_3_future.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/reminder_booking_conflict_numerous_future_reminders_overbooked.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/same_start_time_reminder_booking_conflict_3_future.lrs"
# TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/same_start_time_reminder_booking_conflict_numerous_future_reminders_overbooked.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/simple_channel_change.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/cc_old_live_share_with_recording.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/cc_old_live_share_with_releasing_recording.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/cc_recording_old_live_different_tuners.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/cc_recording_old_new_live_different_services.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/cc_old_t2_recording_t1_new_live_exclusive.lrs"
TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/cc_old_live_share_with_recording_second_live_exclusive.lrs"

if [ "$MODE" = "only" ] ; then
		TEST_NAMES=""
fi

case "$PROJECT" in

    orchid)
		# Orchid tests
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/2sr_plus_live_plus_DA_Share_no_conflict.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/2sr_plus_live_plus_DA_Share_with_conflict.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Create_Assign_Destroy_DA_Job.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Create_Assign_Live_DA_Jobs_with_share.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Create_Assign_Live_DA_Jobs_without_share.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Init_Create_Destroy_DA_Job.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/2_rec_jobs_DA_retry.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Live_DA_rec_with_conflict.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/channel_change_with_old_live_share_DA.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/live_pVod_DA_Update_Priority.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/L++ReplaceDA.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/LiveXSI_replaces_L+DA.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/rec_da_live_channel_change_with_xsi.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/rec_T1_LiveStandby_DA_T2_PTT.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/RecAndLiveOnSameChannelSplitOnTwoTuners.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/L++_should_share_with_DA_rather_than_with_rec.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/rec_da_live_xsi_share.lrs"
		# TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/2_rec_PTT_jobs_DA_retry.lrs"
		
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/GetTuneOptions_2_rec_DA_Share.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/GetTuneOptions_2_rec_SGT_DA_Share.lrs"

		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/GetTuneOptions_while_2SR_MR_Rec_DA.lrs"
		break;;
	pdl)
		# PDL tests
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/create_destroy_3_cdl_jobs.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/create_destroy_cdl_job.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/create_assign_reserved_disk_reservation_failed.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/cdl_booking.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/cdl_booking_conflict.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/cdl_booking_conflict_due_to_another_cdl.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/cdl_booking_conflict_due_to_another_cdl_sucess_after_resource_released.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/cdl_booking_downloading.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/TransferOwnerShip.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/disk_imm_conf_with_transfered_job.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/CDL/cdl_assign_reservation_failed.lrs"
		break;;
	foxtel_pvod)
		# foxtel_pvod tests
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Create_assign_pvod.lrs"
        TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Create_assign_pvod_assign_failed_due_to_foxtel_req.lrs"

		break;;
	mor)
		# MOR tests
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/ed_disk_imm_conf_all_full_automatic_resolution.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/ed_disk_imm_conf_all_full_manual_resolution.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/ed_Create_Assign_Live_Rec_Jobs.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/ed_disk_booking_conflict_not_exist.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/ed_assign_stored_recordings.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/ed_disk_imm_conf_after_reboot.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/External_disk/ed_add_disk_instance.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/External_disk/ed_create_rec_assign_internal_disk.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/External_disk/ed_create_rec_job_with_required_QuotaPart.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/MOR_3sr_internal_preemption_with_XPUSH_recordings.lrs"
		# TBD what happend to this test
		#TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/MOR_1mb_cancel_live_and_sharing.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/disk_imm_conf_user_del_sufficient_set.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/disk_imm_conf_user_del_insufficient_set.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/MOR_2b2b_tune_away.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/MOR_1mb_tune_away.lrs"
		
		break;;
	sky_plus_dualtv)
		# dual tests
		TEST_NAMES=""
		break;;

	foxtel_iq2_4sr)
		# foxtel iq2 tests
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_2sr_same_service_with_RB.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_3SR_Internal_preemption.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_3SR_third_failed.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_live_da_2sr_4_tuner_assigned.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_live_da_2SR_same_service_no_rb.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_live_rb_da_rec_on_same_service.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2/WithRB/adjancent_pvod_on_third_Service.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_Tzav_8.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_tzav_8_stops_live_epg_screen.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_tzav_8_withDA_stops_live_epg_screen.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_3SR_hook.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_3SR_same_service_as_live_rb.lrs"
        TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_rec_clash_stop_pvod.lrs"
        TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2/WithRB/adjancent_pvod_on_third_Service.lrs"
        TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2/WithRB/t4_PVOD_SGT.lrs"
        TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/iq2_2sr_live_pvod_4_tuner_assigned.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/iq2_dtune_defeats_pvod.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/IQ2_2body_2_GT.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Iq2_cancel_rec_in_3sr_for_new_recording.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/Iq2_cancel_rec_in_3sr_for_new_recording_check_updatejob.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/iq2_third_recording_while_3_tuners_Asigned_1_releasing.lrs"
		TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/iq2_third_recording_while_4_tuners_Assigned.lrs"
                TEST_NAMES="${TEST_NAMES} ${TESTS_DIR}/iq2_3sr_pre_tune.lrs"


		break;;
	*)

		# No project specific tests to add
		break;;
esac

# Goto LabRat executable directory
cd c:/legacy/$PROJECT/$BUILD_TYPE/build/labrat/bin/win32

# Run LabRat from command line with the tests listed in TEST_NAMES
./labrat_cmd.exe -r c:/legacy/$PROJECT/$BUILD_TYPE/build/nsnp/fs/NDS $TEST_NAMES 

exit 0

