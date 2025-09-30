db = {
    "directory": {
        "tables": ["Directory"],
        "Directory": [(0, "d_version", "INTEGER", 0, None, 0),
                      (1, "d_size", "INTEGER", 0, None, 0),
                      (2, "d_compressed_size", "INTEGER", 0, None, 0),
                      (3, "d_start_date_time", "INTEGER", 0, None, 0),
                      (4, "d_end_date_time", "INTEGER", 0, None, 0),
                      (5, "d_filename", "TEXT", 0, None, 0),
                      (6, "d_model_id", "INTEGER", 0, None, 0),
                      (7, "d_usage", "INTEGER", 0, None, 0),
                      (8, "d_key_start", "INTEGER", 0, None, 0),
                      (9, "d_key_end", "INTEGER", 0, None, 0),
                      (10, "d_schema_version", "INTEGER", 0, None, 0),
                      (11, "d_lang", "TEXT", 0, None, 0),
                      (12, "d_char_set", "INTEGER", 0, None, 0)]
    },
    "1": {
        "tables": ["Service"],
        "Service": [(0, "s_service_id", "INTEGER", 0, None, 1), (1, "s_ts_id", "INTEGER", 0, None, 1),
                    (2, "s_network_id", "INTEGER", 0, None, 1), (3, "s_handle", "INTEGER", 0, None, 0)]
    },
    "2": {
        "tables": ["Event"],
        "Event": [(0, "e_row_id", "INTEGER32", 0, None, 1), (1, "e_duration", "INTEGER", 0, None, 0),
                  (2, "e_parental_rating", "INTEGER", 0, None, 0), (3, "e_genre", "INTEGER", 0, None, 0),
                  (4, "e_sub_genre", "INTEGER", 0, None, 0), (5, "e_flags", "INTEGER", 0, None, 0),
                  (6, "e_epg_info_bits", "INTEGER", 0, None, 0), (7, "e_content_id", "INTEGER", 0, None, 0),
                  (8, "e_content_id_expiry_date", "INTEGER", 0, None, 0), (9, "e_group_id", "INTEGER", 0, None, 0),
                  (10, "e_group_expiry_date", "INTEGER", 0, None, 0), (11, "e_group_type", "INTEGER", 0, None, 0),
                  (12, "e_event_id", "INTEGER", 0, None, 0), (13, "e_oppv", "TEXT", 0, None, 0),
                  (14, "e_key_handle", "INTEGER", 0, None, 0)]
    },
    "3": {
        "tables": ["String", "String_Index"],
        "String": [(0, "e_string_handle", "INTEGER", 0, None, 1),
                   (1, "e_string", "TEXT", 0, None, 0),
                   (2, "e_string_type", "INTEGER", 0, None, 0)],
        "String_Index": [(0, "e_row_id", "INTEGER", 0, None, 1),
                         (1, "e_string_handle_for_name", "INTEGER", 0, None, 0),
                         (2, "e_string_handle_for_synopsis", "INTEGER", 0, None, 0)]
    },
    "16": {
        "tables": ["Rich_Meta_Data"],
        "Rich_Meta_Data": [(0, "e_content_id", "INETGER", 0, None, 1), (1, "e_audio_type", "INETGER", 0, None, 0),
                           (2, "e_video_format", "INTEGER", 0, None, 0), (3, "e_production_year", "INTEGER", 0, None, 0),
                           (4, "e_subtitle_languages", "TEXT", 0, None, 0), (5, "e_season_number", "INTEGER", 0, None, 0),
                           (6, "e_episode_number", "INTEGER", 0, None, 0), (7, "e_audio_languages", "TEXT", 0, None, 0)]
    },
    "17": {
        "tables": ["Rich_Meta_Data_String", "Rich_Meta_Data_String_Index"],
        "Rich_Meta_Data_String": [(0, "e_string_handle", "INTEGER", 0, None, 1),
                                  (1, "e_string", "TEXT", 0, None, 0),
                                  (2, "e_string_type", "INTEGER", 0, None, 0)],
        "Rich_Meta_Data_String_Index": [(0, "e_content_id", "INTEGER", 0, None, 0),
                                        (1, "e_string_handle", "INTEGER", 0, None, 0),
                                        (2, "e_string_type", "INTEGER", 0, None, 0)]
    }
}

