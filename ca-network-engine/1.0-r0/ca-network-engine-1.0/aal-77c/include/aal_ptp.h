#ifndef __AAL_PTP_H__
#define __AAL_PTP_H__

#include "ca_types.h"

#define DEFAULT_PTP_CLOCK_PERIOD	0x80000000	/* 125MHz, align to 8ns */

typedef struct {
	ca_uint32_t pps_out_en;
	ca_uint32_t pps_width;
	ca_uint32_t s_pps;
} aal_ptp_pps_t;

typedef union {
	struct {
		ca_uint32_t pps_out_en           :  1;
		ca_uint32_t pps_width            :  1;
		ca_uint32_t s_pps                :  1;
	} s;
	ca_uint32_t u32;
} aal_ptp_pps_mask_t;

typedef struct {
	ca_uint32_t tod_en;
	ca_uint32_t tod_uart;
	ca_uint32_t tod_counter;
	ca_uint32_t s_tod ;
} aal_ptp_tod_t;

typedef union {
	struct {
		ca_uint32_t tod_en               :  1;
		ca_uint32_t tod_uart             :  1;
		ca_uint32_t tod_counter          :  1;
		ca_uint32_t s_tod                :  1;
	} s;
	ca_uint32_t u32;
} aal_ptp_tod_mask_t;

typedef union {
    struct {
    	ca_uint32_t ptp_load             :  1;
    	ca_uint32_t ptp_match_time       :  1;
		ca_uint32_t pon_load             :  1;
    } s;
	ca_uint32_t u32;
} aal_ptp_match_load_mask_t;

typedef struct {
	ca_boolean_t ptp_load;
	ca_uint32_t ptp_match_time;
	ca_boolean_t pon_load;
} aal_ptp_match_load_t;

ca_status_t aal_ptp_init(/*CODEGEN_IGNORE_TAG*/CA_IN ca_device_id_t device_id);

ca_status_t aal_ptp_timer_enable_set(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   ca_uint32_t enable);

ca_status_t aal_ptp_timer_enable_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT  ca_uint32_t *enable);

ca_status_t aal_ptp_load_timer_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT   ca_uint64_t *sec,
    CA_OUT   ca_uint32_t *nsec);

ca_status_t aal_ptp_load_timer_set(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   ca_uint64_t sec,
    CA_IN   ca_uint32_t nsec);

ca_status_t aal_ptp_match_load_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT  aal_ptp_match_load_t *load);

ca_status_t aal_ptp_match_load_set(
    CA_IN   ca_device_id_t  device_id,
    CA_IN   aal_ptp_match_load_mask_t mask,
    CA_IN   aal_ptp_match_load_t load);

ca_status_t aal_ptp_timer_get(
    CA_IN   ca_device_id_t  device_id,
    CA_OUT  ca_uint64_t *sec,
    CA_OUT  ca_uint32_t *nsec);

ca_status_t aal_ptp_clock_period_set(
	CA_IN   ca_device_id_t  device_id,
	CA_IN   ca_uint32_t     clock_period);

ca_status_t aal_ptp_clock_period_get(
	CA_IN   ca_device_id_t  device_id,
	CA_OUT  ca_uint32_t     *clock_period);

ca_status_t aal_ptp_two_step_timer_get(
	CA_IN   ca_device_id_t  device_id,
	CA_IN   ca_uint32_t ldpid,
	CA_OUT  ca_uint64_t *sec,
	CA_OUT  ca_uint32_t *nsec);

ca_status_t aal_ptp_rx_timer_get(
	CA_IN   ca_device_id_t  device_id,
	CA_IN   ca_uint32_t lspid,
	CA_OUT  ca_uint64_t *sec,
	CA_OUT  ca_uint32_t *nsec);

ca_status_t aal_ptp_pps_set(
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_ptp_pps_mask_t	mask,
	CA_IN	aal_ptp_pps_t	config);

ca_status_t aal_ptp_pps_get(
	CA_IN	ca_device_id_t		device_id,
	CA_OUT	aal_ptp_pps_t	*config);

ca_status_t aal_ptp_tod_set(
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_ptp_tod_mask_t	mask,
	CA_IN	aal_ptp_tod_t	config);

ca_status_t aal_ptp_tod_get(
	CA_IN	ca_device_id_t		device_id,
	CA_OUT	aal_ptp_tod_t	*config);

ca_status_t aal_ptp_tod_mem_set(
	CA_IN	ca_device_id_t		device_id,
	CA_IN   ca_uint8_t idx,
	CA_IN	ca_uint8_t val);

ca_status_t aal_ptp_tod_mem_get(
	CA_IN	ca_device_id_t		device_id,
	CA_IN   ca_uint8_t idx,
	CA_OUT	ca_uint8_t *val);

ca_status_t aal_ptp_debug_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t value1,
	CA_IN ca_uint64_t value2,
	CA_IN ca_uint32_t value3);

ca_status_t aal_ptp_debug_get(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t  value1,
	CA_IN ca_uint64_t  value2,
	CA_OUT ca_uint32_t *value3);

#endif /* __AAL_PTP_H__ */
