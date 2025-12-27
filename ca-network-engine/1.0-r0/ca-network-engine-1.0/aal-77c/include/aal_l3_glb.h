#ifndef __AAL_L3FE_GLB_H__
#define __AAL_L3FE_GLB_H__

#include "util_table.h"
#include "ca_types.h"


#define CPU_LDPID_HASH_OLSPID 0

typedef enum {
	CPU_LDPID_HASH_SMAC 		= (1),
	CPU_LDPID_HASH_DMAC 		= (2),
	CPU_LDPID_HASH_L3SIP 		= (3),
	CPU_LDPID_HASH_L3DIP 		= (4),
	CPU_LDPID_HASH_L4SPORT 	= (5),
	CPU_LDPID_HASH_L4DPORT 	= (6),
}aal_cpu_remap_hash_target_t;

typedef union {
	ca_uint32_t cpu_pid_mask		: 1;
	ca_uint32_t olspid_hash_en	: 1;
	ca_uint32_t smac_hash_en		: 1;
	ca_uint32_t dmac_hash_en	: 1;
	ca_uint32_t l3sip_hash_en		: 1;
	ca_uint32_t l3dip_hash_en		: 1;
	ca_uint32_t l4sport_hash_en	: 1;
	ca_uint32_t l4dport_hash_en	: 1;
	ca_uint32_t cls_hit_en			: 1;
	ca_uint32_t cls_miss_en		: 1;
	ca_uint32_t flow_hit_en		: 1;
	ca_uint32_t flow_miss_en		: 1;		
}aal_cpu_remap_cfg_mask_t;

typedef struct {
	ca_uint32_t cpu_pid_mask		: 8;		/* bitmask of interested cpu port, avaiable value is 0x0 ~ 0xFF */
	ca_uint32_t olspid_hash_en	: 1;
	ca_uint32_t smac_hash_en		: 1;
	ca_uint32_t dmac_hash_en	: 1;
	ca_uint32_t l3sip_hash_en		: 1;
	ca_uint32_t l3dip_hash_en		: 1;
	ca_uint32_t l4sport_hash_en	: 1;
	ca_uint32_t l4dport_hash_en	: 1;
   	ca_uint32_t rsrvd1               	: 1;
	ca_uint32_t cls_hit_en			: 1;
	ca_uint32_t cls_miss_en		: 1;
	ca_uint32_t flow_hit_en		: 1;
	ca_uint32_t flow_miss_en		: 1;	
	ca_uint32_t rsrvd2               	: 12;
}aal_cpu_remap_cfg_t;

typedef struct {
	ca_uint32_t	left_rotation		: 1;
	ca_uint32_t	shift_0_to_7		: 3;
	ca_uint32_t	xor_process		: 20;	/*sport,dport: 16bits only; others: 20bits*/
}aal_cpu_remap_hash_algo_t;

typedef enum {
	CPU_LDPID_HASH_RESULT_0,
	CPU_LDPID_HASH_RESULT_1,
	CPU_LDPID_HASH_RESULT_2,
	CPU_LDPID_HASH_RESULT_3,
	CPU_LDPID_HASH_RESULT_4,
	CPU_LDPID_HASH_RESULT_5,
	CPU_LDPID_HASH_RESULT_6,
	CPU_LDPID_HASH_RESULT_7,
	CPU_LDPID_HASH_RESULT_8,
	CPU_LDPID_HASH_RESULT_9,
	CPU_LDPID_HASH_RESULT_10,
	CPU_LDPID_HASH_RESULT_11,
	CPU_LDPID_HASH_RESULT_12,
	CPU_LDPID_HASH_RESULT_13,
	CPU_LDPID_HASH_RESULT_14,
	CPU_LDPID_HASH_RESULT_15,
}aal_cpu_remap_hash_result_t;

typedef enum {
	CPU_LDPID_IDX_0,
	CPU_LDPID_IDX_1,
	CPU_LDPID_IDX_2,
	CPU_LDPID_IDX_3,
	CPU_LDPID_IDX_4,
	CPU_LDPID_IDX_5,
	CPU_LDPID_IDX_6,
	CPU_LDPID_IDX_7,
}aal_cpu_remap_dpid_t;

ca_status_t aal_l3_glb_cpu_remap_cfg_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_cfg_mask_t mask,
    CA_IN aal_cpu_remap_cfg_t cfg
);

ca_status_t aal_l3_glb_cpu_remap_cfg_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_cfg_t *cfg
);

ca_status_t aal_l3_glb_cpu_remap_hashsmac_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo
);

ca_status_t aal_l3_glb_cpu_remap_hashsmac_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo
);

ca_status_t aal_l3_glb_cpu_remap_hashdmac_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo
);

ca_status_t aal_l3_glb_cpu_remap_hashdmac_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl3sip_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl3sip_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl3dip_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl3dip_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl4sport_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl4sport_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl4dport_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo
);

ca_status_t aal_l3_glb_cpu_remap_hashl4dport_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo
);

ca_status_t aal_l3_glb_cpu_remap_dpid_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_result_t value0_15,
    CA_IN aal_cpu_remap_dpid_t dpid0_7
);

ca_status_t aal_l3_glb_cpu_remap_dpid_get(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_result_t value0_15,
    CA_OUT aal_cpu_remap_dpid_t *dpid0_7
);

#endif
