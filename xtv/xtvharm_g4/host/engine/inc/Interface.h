
#define MAX_ECMS 6

#define CORRUPT 0x80
#define ADD 0x40
#define ONE_TWO 0x20


typedef struct Cor_Inf{
    XUCHAR   start;
    XUCHAR   pattern;
} CORRUPT_INFO;

typedef XUCHAR PID_FLAGS;

typedef union {
XULONG interface_event_mask;
 struct {
  XULONG payload_unit_start_indicator    :1;
  XULONG transport_priority              :1;
  XULONG changes_of_ES_to_not_scrambled  :1;
  XULONG changes_of_ES_to_even_scrambled :1;
  XULONG changes_of_ES_to_odd_scrambled  :1;
  XULONG discontinuity_indicator         :1;
  XULONG random_access_indicator         :1;
  XULONG ES_priority_indicator           :1;
  XULONG PCR_flag                        :1;
  XULONG OPCR_flag                       :1;
  XULONG splicing_point_flag             :1;
  XULONG transport_private_data_flag     :1;
  XULONG adaptation_field_extension_flag :1;
  XULONG entire_section_filter_match     :1;
  XULONG ECM_polarity_change_to_even     :1;
  XULONG ECM_polarity_change_to_odd      :1;
  XULONG first_recorded_packet           :1;
  XULONG packet_replacement              :1;
  XULONG internal_RASP_tick              :1;
  XULONG spare                           :13;
 } interface_event_bit_mask;
} INTERFACE_STRUCTURE;

/*int get_data();
void print_pids();
int  get_pids();
int get_ecms();
void show_menu();
void init();*/
