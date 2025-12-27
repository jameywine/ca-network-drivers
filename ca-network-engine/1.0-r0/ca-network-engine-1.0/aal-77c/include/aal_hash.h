/*
 * Copyright (c) Cortina-Access Limited 2015.  All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */
/*
 * aal_hash.h: Hardware Abstraction Layer for Hash Engine to access hardware regsiters
 *
 */
#ifndef __AAL_HASH_H__
#define __AAL_HASH_H__

#include <soc/cortina/registers.h>
#include "aal_table.h"
#include "aal_common.h"
#include "aal_l3fe.h"

/***************************************************************************
 * Hash misc
 ***************************************************************************/

#define ACTGRP_HASH_TYPE0_FLOW_NAPTV6_MODE (ACTION_GROUP_18 | ACTION_GROUP_20 | ACTION_GROUP_24)
#define ACTGRP_HASH_TYPE0_FLOW_NORNAL_MODE (ACTION_GROUP_18 | ACTION_GROUP_20)

/* type-1 not used */
#define ACTGRP_HASH_TYPE1_FIB	0

#define ACTGRP_L3_DEFAULT      (ACTION_GROUP_16 | ACTION_GROUP_18 | ACTION_GROUP_19)

/* default fib internal register: 6 * 96 bits */
#define INTERNAL_REG_DEFAULT_FIB_ENTRY_CNT	6
#define INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_BITS	96
#define INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT	3

#define INTERNAL_SRAM_CACHE_FIB_LENGTH	224
#define INTERNAL_SRAM_HALF_ENTRY_CACHE_FIB_LENGTH	(INTERNAL_SRAM_CACHE_FIB_LENGTH<<1)

typedef enum hash_type0_flow_action_mode_e {
	HASH_TYPE0_FLOW_ACTION_MODE_NORMAL = 0, // do not suppot IPv6 NAPT
	HASH_TYPE0_FLOW_ACTION_MODE_NAPTV6 = 1, // suppot IPv6 NAPT
}hash_type0_flow_action_mode_t;

typedef enum hash_actgroup_type_e {
	HASH_ACTGROUP_TYPE_FLOW = 0,
	HASH_ACTGROUP_TYPE_DEFAULT,
	HASH_ACTGROUP_TYPE_HASHTYPE1,
	HASH_ACTGROUP_TYPE_MAX,
}hash_actgroup_type_t;


enum hash_ha_width_conf {
	HASH_HA_WIDTH_CONF_64 = 0,	/* 64-bit (8-byte)*/
	HASH_HA_WIDTH_CONF_128,
	HASH_HA_WIDTH_CONF_192,		/* (3*64-bit) */
	HASH_HA_WIDTH_CONF_256,
	HASH_HA_WIDTH_CONF_384,		/* (3*128-bit) */
	HASH_HA_WIDTH_CONF_512,
	HASH_HA_WIDTH_CONF_768,		/* (3*256-bit) */
	HASH_HA_WIDTH_CONF_1024,
};

enum hash_ha_width_bytes {
	HASH_HA_WIDTH_BYTES_64 = 8,	/* 64-bit (8-byte)*/
	HASH_HA_WIDTH_BYTES_128 = 16,
	HASH_HA_WIDTH_BYTES_192 = 24,		/* (3*64-bit) */
	HASH_HA_WIDTH_BYTES_256 = 32,
	HASH_HA_WIDTH_BYTES_384 = 48,		/* (3*128-bit) */
	HASH_HA_WIDTH_BYTES_512 = 64,
	HASH_HA_WIDTH_BYTES_768 = 96,		/* (3*256-bit) */
	HASH_HA_WIDTH_BYTES_1024 = 128,
};


enum hash_ha_width_bits {
	HASH_HA_WIDTH_BITS_64 = 64,	/* 64-bit (8-byte)*/
	HASH_HA_WIDTH_BITS_128 = 128,
	HASH_HA_WIDTH_BITS_192 = 192,		/* (3*64-bit) */
	HASH_HA_WIDTH_BITS_256 = 256,
	HASH_HA_WIDTH_BITS_384 = 384,		/* (3*128-bit) */
	HASH_HA_WIDTH_BITS_512 = 512,
	HASH_HA_WIDTH_BITS_768 = 768,		/* (3*256-bit) */
	HASH_HA_WIDTH_BITS_1024 = 1024,
};

enum hash_ht_size_cpnf {
	HASH_HT_SIZE_CONF_512 = 0,
	HASH_HT_SIZE_CONF_1K,
	HASH_HT_SIZE_CONF_2K,
	HASH_HT_SIZE_CONF_4K,
	HASH_HT_SIZE_CONF_8K,
	HASH_HT_SIZE_CONF_16K,
	HASH_HT_SIZE_CONF_32K,
	HASH_HT_SIZE_CONF_64K,
};

enum hash_ht_size_num {
	HASH_HT_SIZE_NUM_512 = 1 << 9,
	HASH_HT_SIZE_NUM_1K = 1 << 10,
	HASH_HT_SIZE_NUM_2K = 2 * HASH_HT_SIZE_NUM_1K,
	HASH_HT_SIZE_NUM_4K = 4 * HASH_HT_SIZE_NUM_1K,
	HASH_HT_SIZE_NUM_8K = 8 * HASH_HT_SIZE_NUM_1K,
	HASH_HT_SIZE_NUM_16K = 16 * HASH_HT_SIZE_NUM_1K,
	HASH_HT_SIZE_NUM_32K = 32 * HASH_HT_SIZE_NUM_1K,
	HASH_HT_SIZE_NUM_64K = 64 * HASH_HT_SIZE_NUM_1K,
};

enum hash_hb_size_conf {
	HASH_HB_SIZE_CONF_4 = 0, /* slot[1:0]. use 2 bits */
	HASH_HB_SIZE_CONF_8,
	HASH_HB_SIZE_CONF_16,
	HASH_HB_SIZE_CONF_32,
};

enum hash_hb_size_num {
	HASH_HB_SIZE_NUM_4 = 4, /* slot[1:0]. use 2 bits */
	HASH_HB_SIZE_NUM_8 = 8,
	HASH_HB_SIZE_NUM_16 = 16,
	HASH_HB_SIZE_NUM_32 = 32,
};

enum hash_ct_size_conf {
	HASH_CT_CONF_DISABLE = 0,
	HASH_CT_SIZE_CONF_256,
	HASH_CT_SIZE_CONF_512,
	HASH_CT_SIZE_CONF_1K,
	HASH_CT_SIZE_CONF_2K,
};

enum hash_ct_size_num {
	HASH_CT_NUM_DISABLE = 0,
	HASH_CT_SIZE_NUM_256 = 1 << 8,
	HASH_CT_SIZE_NUM_512 = 1 << 9,
	HASH_CT_SIZE_NUM_1K = 1 << 10,
	HASH_CT_SIZE_NUM_2K = 2 * HASH_CT_SIZE_NUM_1K,
};

enum hash_key_select {
	HASH_KEY_CRC16,
	HASH_KEY_SUM16 = 2,
	HASH_KEY_XOR16,
	HASH_KEY_SEL_MAX =64,
};

typedef enum hash_default_fib_mode_select_e {
	HASH_DEFAULT_FIB_MODE_SHARED_SRAM = 0,
	HASH_DEFAULT_FIB_MODE_INTERNAL_REG,
	HASH_DEFAULT_FIB_MODE_MAX,
}hash_default_fib_mode_select_t;

typedef enum hash_cache_fib_mode_select_e {
	HASH_CACHE_FIB_MODE_SHARED_SRAM = 0,
	HASH_CACHE_FIB_MODE_INTERNAL_SRAM,
	HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY,
	HASH_CACHE_FIB_MODE_MAX,
}hash_cache_fib_mode_select_t;

int aal_hash_mem_init(void);
int aal_hash_hash_overflow_table_size_get(uint16_t *hashOfTbl_size);
int aal_hash_hash_table_size_set(uint32_t hashTbl_size, uint32_t hashBucket_size, uint32_t hashAction_width);
int aal_hash_hash_table_size_get(uint32_t *hashTbl_size, uint32_t *hashBucket_size, uint32_t *hashAction_width);
int aal_hash_cache_table_size_set(uint32_t cacheTbl_size, uint32_t cacheAction_width, hash_cache_fib_mode_select_t cache_fib_mode);
int aal_hash_cache_table_size_get(uint32_t *cacheTbl_size, uint32_t *cacheAction_width, hash_cache_fib_mode_select_t *cache_fib_mode);
int aal_hash_cache_age0_hit_set(bool if_cache_age0_hit);
int aal_hash_cache_age0_hit_get(bool *if_cache_age0_hit);

int aal_hash_hash_dafAction_size_set(uint32_t defAction_width);
int aal_hash_hash_dafAction_size_get(uint32_t *defAction_width);
int aal_hash_hash_overflowAction_size_set(uint32_t overflowAction_width);
int aal_hash_hash_overflowAction_size_get(uint32_t *overflowAction_width);

void aal_hash_mask_unmask(aal_hash_mask_t *mask);

int aal_hash_init(void);
int aal_hash_key_selection(uint32_t  profile_id);
int aal_hash_key_sw_reload(void);

/***************************************************************************
 * Hash Profile
 ***************************************************************************/

#define NUM_TUPLE	8	/* how many tuples in a profile */
#define	L3_HASH_ENGINE	1

typedef enum {
	HASH_PROFILE_0 = 0,
	HASH_PROFILE_1,
	HASH_PROFILE_2,
	HASH_PROFILE_3,
	HASH_PROFILE_4,
	HASH_PROFILE_5,
	HASH_PROFILE_6,
	HASH_PROFILE_7,		// bypass Hash engine

	HASH_PROFILE_MAX = HASH_PROFILE_7,
} aal_hash_profile_id_e;

typedef struct {
	uint8_t	dpid			: 6;
	uint8_t	dpid_vld		: 1;
	uint8_t	bypass_next		: 1;
} __attribute__((packed)) aal_hash_dbl_chk_fail_ctrl_t;


int aal_hash_profile_init(uint32_t profile_id, uint8_t EmpMiss_defAct_idx, uint8_t ageMiss_defAct_idx, uint32_t type0_action_mask, uint32_t type1_action_mask);
int aal_hash_profile_defAct_update(uint32_t profile_id, uint8_t EmpMiss_defAct_idx, uint8_t ageMiss_defAct_idx);

int aal_hash_profile_tuple_add(
	uint32_t profile_id,
	aal_hash_tuple_type_e tuple_type,
	uint8_t priority,
	aal_hash_mask_t hash_mask,
	uint8_t *mask_id,
	uint8_t *tuple_idx);

int aal_hash_profile_tuple_del(
	uint32_t profile_id,
	uint8_t tuple_idx);

/***************************************************************************
 * Hash NPTv6 Prefix table
 ***************************************************************************/
#define HASH_NPT6_PREFIX_ADDR_MAX 16
typedef struct hash_npt6_prefix_addr_entry_s {
	uint64_t	ipv6_prefix;
} __attribute__((packed)) hash_npt6_prefix_addr_entry_t;

/***************************************************************************
 * Hash Aging
 ***************************************************************************/

/* The size of register AGING_GRANULARITY is 30 bits; its max value is 0x3FFFFFFF.
 * It decreases one every 4096 clocks.
 * When the register reaches zero, the age of all hash entries deceases one.
 *
 * The valid range of age for each hash entry is 0 to 7.
 * 7 means static entry, no aging. 0 means aged out.
 *
 * Therefore, the max aging clocks are (0x3FFFFFFF * 4096 * 6).
 */

typedef enum {
	HASH_AGING_0 = 0, /* the entry is invalid */
	HASH_AGING_1,
	HASH_AGING_2,
	HASH_AGING_3,
	HASH_AGING_4,
	HASH_AGING_5,
	HASH_AGING_6, /* 1~6: the entry is valid and might be aged-out. */
	HASH_AGING_7, /* the entry is valid, and is a static entry that will not be aged-out. */

	HASH_AGING_INVALID = HASH_AGING_0,
	HASH_AGING_START = HASH_AGING_6,
	HASH_AGING_STATIC = HASH_AGING_7,
} aal_hash_aging_e;

#define HASH_AGING_UNIT		4096		/* clocks; unit of granularity */
#define HASH_INIT_AGE_TIME	1500		/* seconds */

typedef volatile union {
	struct {
		uint32_t	slot_0 : 4;
		uint32_t	slot_1 : 4;
		uint32_t	slot_2 : 4;
		uint32_t	slot_3 : 4;
		uint32_t	slot_4 : 4;
		uint32_t	slot_5 : 4;
		uint32_t	slot_6 : 4;
		uint32_t	slot_7 : 4;
	} bf;
	uint32_t	wrd;
} __attribute__((packed)) aal_hash_age_t;

typedef volatile struct {
	aal_hash_age_t age0;
	aal_hash_age_t age1;
	aal_hash_age_t age2;
	aal_hash_age_t age3;
} __attribute__((packed)) aal_hash_age_tbl_t;

/***************************************************************************
 * Cache Hash Aging
 ***************************************************************************/

typedef enum {
	CACHE_HASH_AGING_0 = 0, /* the entry is invalid */
	CACHE_HASH_AGING_1,
	CACHE_HASH_AGING_2, /* 1~2: the entry is valid and might be aged-out. */
	CACHE_HASH_AGING_3, /* the entry is valid, and it is a static entry that will not be aged-out. */

	CACHE_HASH_AGING_INVALID = CACHE_HASH_AGING_0,
	CACHE_HASH_AGING_START = CACHE_HASH_AGING_2,
	CACHE_HASH_AGING_STATIC = CACHE_HASH_AGING_3,
} aal_cache_hash_aging_e;

#define CACHE_HASH_AGING_UNIT	256		/* clocks; unit of granularity */

/*************************************************************************
 * overflow hash value
 *************************************************************************/

typedef volatile struct {
	uint32_t	crc32		: 32;
	uint32_t	crc16		: 16;
	uint32_t	profile		: 4;
	uint32_t	reserved	: 12;
} __attribute__((packed)) aal_overflow_hash_t;

int aal_hash_aging_timer_set(unsigned int time);
int aal_hash_aging_timer_get(unsigned int *time);
int aal_hash_current_granularity_get(unsigned int *granularity);
int aal_hash_age_set(aal_table_e table_id, unsigned int idx, unsigned int age);
int aal_hash_age_get(aal_table_e table_id, unsigned int idx, unsigned int *age, unsigned int *time);

/***************************************************************************
 * AAL table, L3FE_FE_L3E_HS_MASK_MEM_ACCESS for Mask Table
 ***************************************************************************/

#define HASH_MASK_TBL_ENTRY_MAX	64

int aal_mask_tbl_entry_add(aal_hash_mask_t *entry, unsigned int *rslt_idx);
int aal_mask_tbl_entry_del(unsigned int rslt_idx);

/***************************************************************************
 * AAL table: Hash Table
 ***************************************************************************/

#define HASH_HASH_TBL_ENTRY_MAX		65536
#define HASH_HASH_CACHE_ENTRY_MAX	2048

int _hash_tbls_init(void);
void _hash_tbls_exit(void);

/***************************************************************************
 * AAL table, L3FE_FE_L3E_HS_OVERFLOW_HASH_ACCESS for Overflow Table
 ***************************************************************************/

#define HASH_OVERFLOW_TBL_ENTRY_MAX	64

/***************************************************************************
 * AAL table, FE_L3E_HS_IND_X for Hash Action
 ***************************************************************************/

#define HASH_HASH_ACTION_ENTRY_MAX	HASH_HASH_TBL_ENTRY_MAX
#define HASH_HASH_IDX_OVERFLOW_FLAG	0x10000		/* indicate the entry is in overflow table */
#define HASH_HASH_IDX_MASK		0xFFFF		/* mask for hash index for hash table and overflow table */


typedef struct hash_hash_action_entry_s {
	/* No matter CFG.HA_WIDTH is, 1024 bits are always available. */
	uint64_t	reserved_0;
	uint64_t	reserved_1;
	uint64_t	reserved_2;
	uint64_t	reserved_3;
	uint64_t	reserved_4;
	uint64_t	reserved_5;
	uint64_t	reserved_6;
	uint64_t	reserved_7;
} __attribute__((packed))hash_hash_action_entry_t;

/***************************************************************************
 * AAL table: Overflow Action
 ***************************************************************************/

#define HASH_OVERFLOW_ACTION_ENTRY_MAX	64

typedef struct hash_overflow_action_entry_s {
	uint64_t	reserved_0;
	uint64_t	reserved_1;
	uint64_t	reserved_2;
	uint64_t	reserved_3;
	uint64_t	reserved_4;
	uint64_t	reserved_5;
	uint64_t	reserved_6;
	uint64_t	reserved_7;
} __attribute__((packed)) hash_overflow_action_entry_t;

/***************************************************************************
 * AAL table, FE_L3E_HS_IND_X for Default Action
 ***************************************************************************/

#define HASH_DEFAULT_ACTION_ENTRY_MAX	32

typedef struct hash_default_action_entry_s {
	uint64_t	reserved_0;
	uint64_t	reserved_1;
	uint64_t	reserved_2;
	uint64_t	reserved_3;
	uint64_t reserved_4;
	uint64_t reserved_5;
	uint64_t reserved_6;
	uint64_t reserved_7;
} __attribute__((packed)) hash_default_action_entry_t;

/***************************************************************************
 * Hash Action
 ***************************************************************************/

typedef struct hash_action_flow_normal_mode_s {
	HASH_ACTION_GROUP_18;
	HASH_ACTION_GROUP_20;
}__attribute__((packed)) hash_action_flow_normal_mode_t;

typedef struct hash_action_flow_naptv6_mode_s {
	HASH_ACTION_GROUP_18;
	HASH_ACTION_GROUP_20;
	HASH_ACTION_GROUP_24;
}__attribute__((packed)) hash_action_flow_naptv6_mode_t;

typedef struct hash_action_default_s {
	HASH_ACTION_GROUP_16;
	HASH_ACTION_GROUP_18;
	HASH_ACTION_GROUP_19;
} __attribute__((packed)) hash_action_default_t;


typedef struct aal_cache_hash_s {
	union
	{
		struct{
			uint32_t crc32		: 32 ;
			uint32_t crc16		: 13 ; /* bits 12:0 */
			uint32_t slot		:  5 ; /* bits 17:13 */
			uint32_t location	:  1 ; /* bits 18:18 */
			uint32_t pri			:  2 ; /* bits 20:19 */
			uint32_t age			:  2 ; /* bits 22:21 */
			uint32_t rsrvd1		:  9 ;
			uint32_t rsrvd2		:  32 ;
			uint32_t rsrvd3		:  32 ;
			uint32_t rsrvd4		:  32 ;
			uint32_t rsrvd5		:  32 ;
			uint32_t rsrvd6		:  32 ;
		}cache_key;
		struct{
			uint32_t	reserved_0;
			uint32_t	reserved_1;
			uint32_t	reserved_2;
			uint32_t	reserved_3;
			uint32_t 	reserved_4;
			uint32_t 	reserved_5;
			uint32_t	reserved_6;
		}cache_fib;
	};
} __attribute__((packed)) aal_cache_hash_t;

int aal_hash_actionGrpBitmask_get(hash_actgroup_type_t actionGrpType, uint32_t *actBitmask);
int aal_hash_actionGrpBitmask_length_get(uint32_t actBitmask, uint32_t *bits);
ca_status_t aal_hash_default_action_add(hash_default_action_entry_t *default_action, uint32_t *default_action_idx, uint32_t default_action_mask);
ca_status_t aal_hash_default_action_del(uint32_t default_action_idx);

ca_status_t aal_hash_action_update (
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_hash_action_t	*hash_action,
	CA_IN	aal_hash_tuple_type_e	hash_type,
	CA_IN	uint32_t		mask_id,
	CA_IN	uint32_t		profile_id,
	CA_OUT	uint32_t		hash_idx);

ca_status_t aal_hash_value_cal(
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_hash_key_t		*hash_key,
	CA_IN	ca_uint32_t 	mask_id,
	CA_IN	uint32_t		profile_id,
	CA_OUT aal_hash_value_t *hash_value);

ca_status_t aal_hash_add_with_no_crc_calulate (
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_hash_key_t		*hash_key,
	CA_IN	aal_hash_value_t	hash_value,
	CA_IN	bool				if_hash_value_xor32_val,
	CA_IN	aal_hash_action_t	*hash_action,
	CA_IN	aal_hash_tuple_type_e	hash_type,
	CA_IN	aal_hash_aging_e	hash_age,
	CA_IN	uint32_t		mask_id,
	CA_IN	uint32_t		profile_id,
	CA_OUT	uint32_t		*hash_idx);

ca_status_t aal_hash_add (
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_hash_key_t		*hash_key,
	CA_IN	aal_hash_action_t	*hash_action,
	CA_IN	aal_hash_tuple_type_e	hash_type,
	CA_IN	aal_hash_aging_e	hash_age,
	CA_IN	uint32_t		mask_id,
	CA_IN	uint32_t		profile_id,
	CA_OUT	uint32_t		*hash_idx);

ca_status_t aal_hash_add_with_no_crc_calulate_by_idx (
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_hash_key_t		*hash_key,
	CA_IN	aal_hash_value_t	hash_value,
	CA_IN	bool				if_hash_value_xor32_val,
	CA_IN	aal_hash_action_t	*hash_action,
	CA_IN	aal_hash_tuple_type_e	hash_type,
	CA_IN	aal_hash_aging_e	hash_age,
	CA_IN	uint32_t		mask_id,
	CA_IN	uint32_t		profile_id,
	CA_OUT	uint32_t		hash_idx);

ca_status_t aal_hash_add_by_idx (
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_hash_key_t		*hash_key,
	CA_IN	aal_hash_action_t	*hash_action,
	CA_IN	aal_hash_tuple_type_e	hash_type,
	CA_IN	aal_hash_aging_e	hash_age,
	CA_IN	uint32_t		mask_id,
	CA_IN	uint32_t		profile_id,
	CA_OUT	uint32_t		hash_idx,
	CA_OUT	aal_hash_value_t	*hash_value);

ca_status_t aal_hash_delete (
	CA_IN	ca_device_id_t		device_id,
	CA_IN	uint32_t		hash_idx);

ca_status_t aal_hash_flush (
	CA_IN	ca_device_id_t		device_id);

int aal_hash_flow_entry_show(
	CA_IN	uint32_t	hash_idx);

int aal_hash_flow_entry_show_all(void);

ca_status_t aal_hash_action_mode_set (
CA_IN	ca_device_id_t		device_id,
CA_IN hash_type0_flow_action_mode_t mode);

ca_status_t aal_hash_action_mode_get (
	CA_IN	ca_device_id_t		device_id,
	CA_OUT hash_type0_flow_action_mode_t *mode);

ca_status_t aal_hash_npt6_prefix_addr_entry_add (
CA_IN	ca_device_id_t		device_id,
CA_IN	hash_npt6_prefix_addr_entry_t *prefix,
CA_OUT	unsigned int		*rslt_idx);

ca_status_t aal_hash_npt6_prefix_addr_entry_del (
CA_IN	ca_device_id_t		device_id,
CA_IN	unsigned int		idx);

ca_status_t aal_hash_npt6_prefix_addr_entry_get (
CA_IN	ca_device_id_t		device_id,
CA_IN	unsigned int		idx,
CA_OUT	hash_npt6_prefix_addr_entry_t *prefix);

ca_status_t aal_hash_cache_count_get(
	CA_IN	ca_device_id_t	device_id,
	CA_OUT	uint32_t	*ut_cnt);

ca_status_t aal_hash_crc_hw_offload (
	CA_IN	ca_device_id_t	device_id,
	CA_IN	L3FE_HDR_I_t	*hdr_i,
	CA_IN	uint32_t	mask_id,
	CA_OUT	uint32_t	*crc32,
	CA_OUT	uint16_t	*crc16);

int aal_hash_cache_invalidate(unsigned int hash_idx, unsigned int hash_crc16);
int aal_hash_cache_allocation(
	unsigned int hash_idx,
	unsigned int hash_crc16,
	unsigned char loc,
	unsigned char age,
	unsigned char priority);

int aal_hash_cache_hash_index_get(
CA_IN	unsigned int hash_idx,
CA_OUT	unsigned int *cache_hash_idx);

int aal_hash_cache_aqm_static_entry_add(
	CA_IN	unsigned int hash_idx,
	CA_OUT	unsigned int *cache_hash_idx);

int aal_hashtbl_hash_key_set(unsigned int hash_idx, aal_hash_key_t *hash_key);
int aal_hashtbl_hash_key_get(unsigned int hash_idx, aal_hash_key_t **hash_key);
int aal_hash_traffic_status_get(aal_table_e table_id, unsigned int idx, unsigned int *trfStatus);

/***************************************************************************
 * AQM AAL table
 ***************************************************************************/
typedef enum {
	AQM_ACTION_TYPE_PIE_DROP	= 0,
	AQM_ACTION_TYPE_MIDIFY_COS 	= 1,
} aal_aqm_action_type_e;

 typedef enum {
	 AQM_FLOW_TYPE_BITMASK_SMALL 	= (0x1<<0),
	 AQM_FLOW_TYPE_BITMASK_MIDDLE 	= (0x1<<1),
	 AQM_FLOW_TYPE_BITMASK_BIG 		= (0x1<<2),
 } aal_aqm_flow_type_bitmask_e;
	 
 typedef enum {
	 AQM_FLOW_PROTO_BITMASK_TCP 		= (0x1<<0),
	 AQM_FLOW_PROTO_BITMASK_UDP 		= (0x1<<1),
	 AQM_FLOW_PROTO_BITMASK_OTHER		= (0x1<<2),
 } aal_aqm_flow_protocol_bitmask_e;

 typedef enum {
	 AQM_FLOW_TYPE_SMALL  	= 0,
	 AQM_FLOW_TYPE_MIDDLE	= 1,
	 AQM_FLOW_TYPE_BIG 	 	= 2,
} aal_aqm_flow_type_e;

 typedef enum {
	 AQM_FLOW_PROTO_INVALID	= 0,
	 AQM_FLOW_PROTO_TCP		= 1,
	 AQM_FLOW_PROTO_UDP		= 2,
	 AQM_FLOW_PROTO_OTHER	= 3,
 } aal_aqm_flow_protocol_e;
	 
 typedef struct l3fe_hash_aqm_cfg_s {
	ca_uint32_t	aqm_enable	: 1;
	ca_uint32_t	mib_mode	: 1;
	aal_aqm_action_type_e 			action_type;
	aal_aqm_flow_type_bitmask_e 	cos_enable_mask;
	ca_uint32_t	small_cos	: 3;
	ca_uint32_t	middle_cos	: 3;
	ca_uint32_t	big_cos		: 3;
	aal_aqm_flow_protocol_bitmask_e middle_protocol_mask;
	aal_aqm_flow_protocol_bitmask_e big_protocol_mask;
} l3fe_hash_aqm_cfg_t;

 typedef struct l3fe_hash_aqm_timer_cfg_s {
	ca_uint32_t	pktSize_window_shift	: 5;
	ca_uint32_t	timer_interval			: 23;
	ca_uint32_t	byteCnt_weight_shift	: 4;
} l3fe_hash_aqm_timer_cfg_t;

 typedef struct l3fe_hash_aqm_middle_cfg_s {
	ca_uint32_t	byteCnt_threshold_on	: 13;
	ca_uint32_t	byteCnt_threshold_off	: 13;
	ca_uint32_t	pktSize_threshold_on	: 4;
} l3fe_hash_aqm_middle_cfg_t;

 typedef struct l3fe_hash_aqm_big_cfg_s {
	ca_uint32_t	byteCnt_threshold_on	: 13;
	ca_uint32_t	byteCnt_threshold_off	: 13;
	ca_uint32_t	pktSize_threshold_on	: 4;
} l3fe_hash_aqm_big_cfg_t;

#define L3FE_AQM_FLOW_STAT_MAX 2048
 typedef struct l3fe_hash_aqm_flow_stat_tbl_entry_s {

 	/*word 0-1 */
 	aal_aqm_flow_protocol_e	flow_proto	: 2; 	/*bits [1:0]*/
	ca_uint32_t	avg_byteCnt				: 13;	/*bits [14:2]*/
 	aal_aqm_flow_type_e		flow_type	: 2;	/*bits [16:15]*/
	ca_uint32_t	window_pktSize			: 20;	/*bits [36:17]*/
	ca_uint32_t	cur_byteCnt				: 13;	/*bits [49:37]*/
	ca_uint32_t	rsvd0_1					: 14;	/*bits [63:50]*/

	/*word 2-6 */
	ca_uint32_t	rsvd2					: 32;
	ca_uint32_t	rsvd3					: 32;
	ca_uint32_t	rsvd4					: 32;
	ca_uint32_t	rsvd5					: 32;
	ca_uint32_t	rsvd6					: 32;
	
} __attribute__((packed)) l3fe_hash_aqm_flow_stat_tbl_entry_t;

 typedef struct l3fe_hash_aqm_flow_mib_tbl_entry_s {

 	/*word 0-1 */
 	ca_uint32_t	byteCnt					: 32;	/*bits [31:0]*/
 	ca_uint32_t	pktCnt					: 18; 	/*bits [49:32]*/
	ca_uint32_t	rsvd0_1					: 14;	/*bits [63:50]*/

	/*word 2-6 */
	ca_uint32_t	rsvd2					: 32;
	ca_uint32_t	rsvd3					: 32;
	ca_uint32_t	rsvd4					: 32;
	ca_uint32_t	rsvd5					: 32;
	ca_uint32_t	rsvd6					: 32;
	
} __attribute__((packed)) l3fe_hash_aqm_flow_mib_tbl_entry_t;


int aal_l3fe_hash_aqm_cfg_set(l3fe_hash_aqm_cfg_t aqm_cfg);
int aal_l3fe_hash_aqm_cfg_get(l3fe_hash_aqm_cfg_t *aqm_cfg);
int aal_l3fe_hash_aqm_timer_cfg_set(l3fe_hash_aqm_timer_cfg_t aqm_timer_cfg);
int aal_l3fe_hash_aqm_timer_cfg_get(l3fe_hash_aqm_timer_cfg_t *aqm_timer_cfg);
int aal_l3fe_hash_aqm_middle_cfg_set(l3fe_hash_aqm_middle_cfg_t aqm_mid_cfg);
int aal_l3fe_hash_aqm_middle_cfg_get(l3fe_hash_aqm_middle_cfg_t *aqm_mid_cfg);
int aal_l3fe_hash_aqm_big_cfg_set(l3fe_hash_aqm_big_cfg_t aqm_big_cfg);
int aal_l3fe_hash_aqm_big_cfg_get(l3fe_hash_aqm_big_cfg_t *aqm_big_cfg);

//AQM statistic api
int aal_l3fe_hash_aqm_flow_stat_entry_add (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_stat_tbl_entry_t *entry);
int aal_l3fe_hash_aqm_flow_stat_entry_set (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_stat_tbl_entry_t *entry);
int aal_l3fe_hash_aqm_flow_stat_entry_del (
CA_IN	unsigned int		idx);
int aal_l3fe_hash_aqm_flow_stat_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_stat_tbl_entry_t *entry);
int aal_l3fe_hash_aqm_flow_stat_table_flush(void);

//AQM mib api
int aal_l3fe_hash_aqm_flow_mib_entry_add (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_mib_tbl_entry_t *entry);

int aal_l3fe_hash_aqm_flow_mib_entry_set (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_mib_tbl_entry_t *entry);

int aal_l3fe_hash_aqm_flow_mib_entry_del (
CA_IN	unsigned int		idx);
int aal_l3fe_hash_aqm_flow_mib_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_mib_tbl_entry_t *entry);
int aal_l3fe_hash_aqm_flow_mib_table_flush(void);


#endif /* __AAL_HASH_H__ */
