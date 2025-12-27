#include <soc/cortina/registers.h>
#include "osal_common.h"
#include "aal_l3_glb.h"
#include "aal_common.h"
#include "aal_table.h"


ca_status_t aal_l3_glb_cpu_remap_cfg_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_cfg_mask_t mask,
    CA_IN aal_cpu_remap_cfg_t cfg)
{
	L3FE_GLB_LDPID_REMAP_CTRL_t mapCtrl;

	mapCtrl.wrd = CA_NE_REG_READ(L3FE_GLB_LDPID_REMAP_CTRL);
	
	if(mask.cls_hit_en)
		mapCtrl.bf.cls_hit_en = cfg.cls_hit_en;
	if(mask.cls_miss_en)
		mapCtrl.bf.cls_mis_en = cfg.cls_miss_en;
	if(mask.flow_hit_en)
		mapCtrl.bf.flw_hit_en = cfg.flow_hit_en;
	if(mask.flow_miss_en)
		mapCtrl.bf.flw_mis_en = cfg.flow_miss_en;

	if(mask.cpu_pid_mask)
		mapCtrl.bf.ldpid_mask = cfg.cpu_pid_mask;
	
	if(mask.olspid_hash_en) {
		mapCtrl.bf.ldpid_tuple_mask &= ~(1<<CPU_LDPID_HASH_OLSPID);
		mapCtrl.bf.ldpid_tuple_mask |= (cfg.olspid_hash_en << CPU_LDPID_HASH_OLSPID);
	}
	if(mask.smac_hash_en) {
		mapCtrl.bf.ldpid_tuple_mask &= ~(1<<CPU_LDPID_HASH_SMAC);
		mapCtrl.bf.ldpid_tuple_mask |= (cfg.smac_hash_en << CPU_LDPID_HASH_SMAC);
	}
	if(mask.dmac_hash_en) {
		mapCtrl.bf.ldpid_tuple_mask &= ~(1<<CPU_LDPID_HASH_DMAC);
		mapCtrl.bf.ldpid_tuple_mask |= (cfg.dmac_hash_en << CPU_LDPID_HASH_DMAC);
	}
	if(mask.l3sip_hash_en) {
		mapCtrl.bf.ldpid_tuple_mask &= ~(1<<CPU_LDPID_HASH_L3SIP);
		mapCtrl.bf.ldpid_tuple_mask |= (cfg.l3sip_hash_en << CPU_LDPID_HASH_L3SIP);
	}
	if(mask.l3dip_hash_en) {
		mapCtrl.bf.ldpid_tuple_mask &= ~(1<<CPU_LDPID_HASH_L3DIP);
		mapCtrl.bf.ldpid_tuple_mask |= (cfg.l3dip_hash_en << CPU_LDPID_HASH_L3DIP);
	}
	if(mask.l4sport_hash_en) {
		mapCtrl.bf.ldpid_tuple_mask &= ~(1<<CPU_LDPID_HASH_L4SPORT);
		mapCtrl.bf.ldpid_tuple_mask |= (cfg.l4sport_hash_en << CPU_LDPID_HASH_L4SPORT);
	}
	if(mask.l4dport_hash_en) {
		mapCtrl.bf.ldpid_tuple_mask &= ~(1<<CPU_LDPID_HASH_L4DPORT);
		mapCtrl.bf.ldpid_tuple_mask |= (cfg.l4dport_hash_en << CPU_LDPID_HASH_L4DPORT);
	}

	CA_NE_REG_WRITE(mapCtrl.wrd, L3FE_GLB_LDPID_REMAP_CTRL);

	return AAL_E_OK;
}

ca_status_t aal_l3_glb_cpu_remap_cfg_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_cfg_t *cfg)
{
	ca_uint32_t *ptr = cfg;
	
	*ptr = CA_NE_REG_READ(L3FE_GLB_LDPID_REMAP_CTRL);

	return AAL_E_OK;
}

static ca_status_t _aal_l3_glb_cpu_remap_hash_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_target_t tuple,
    CA_IN aal_cpu_remap_hash_algo_t algo)
{
	ca_uint32_t reg=0, data=0;
	ca_uint8_t _24bitsreg=0; 

	switch(tuple)
	{
		case CPU_LDPID_HASH_SMAC:
			reg = L3FE_GLB_LDPID_REMAP_SMAC_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_DMAC:
			reg = L3FE_GLB_LDPID_REMAP_DMAC_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_L3SIP:
			reg = L3FE_GLB_LDPID_REMAP_SIP_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_L3DIP:
			reg = L3FE_GLB_LDPID_REMAP_DIP_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_L4SPORT:
			reg = L3FE_GLB_LDPID_REMAP_SPORT_PRO;
			_24bitsreg = FALSE;
			break;
		case CPU_LDPID_HASH_L4DPORT:
			reg = L3FE_GLB_LDPID_REMAP_DPORT_PRO;
			_24bitsreg = FALSE;
			break;
		default:
			break;
	}

	if(reg) {

		if(_24bitsreg) {
			data = algo.left_rotation << 23;
			data |= algo.shift_0_to_7 << 20;
			data |= algo.xor_process & 0xFFFFF;
		} else {
			data = algo.left_rotation << 19;
			data |= algo.shift_0_to_7 << 16;
			data |= algo.xor_process & 0xFFFF;
		}
		
		CA_NE_REG_WRITE(data, reg);
	}

	return AAL_E_OK;
}

static ca_status_t _aal_l3_glb_cpu_remap_hash_get(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_target_t tuple,
    CA_OUT aal_cpu_remap_hash_algo_t *algo)
{
	ca_uint32_t reg=0, data=0;
	ca_uint8_t _24bitsreg=0; 

	if ((tuple == 0) || (tuple > CPU_LDPID_HASH_L4DPORT)) {
		return CA_E_PARAM;
	}
	
	switch(tuple)
	{
		case CPU_LDPID_HASH_SMAC:
			reg = L3FE_GLB_LDPID_REMAP_SMAC_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_DMAC:
			reg = L3FE_GLB_LDPID_REMAP_DMAC_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_L3SIP:
			reg = L3FE_GLB_LDPID_REMAP_SIP_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_L3DIP:
			reg = L3FE_GLB_LDPID_REMAP_DIP_PRO;
			_24bitsreg = TRUE;
			break;
		case CPU_LDPID_HASH_L4SPORT:
			reg = L3FE_GLB_LDPID_REMAP_SPORT_PRO;
			_24bitsreg = FALSE;
			break;
		case CPU_LDPID_HASH_L4DPORT:
			reg = L3FE_GLB_LDPID_REMAP_DPORT_PRO;
			_24bitsreg = FALSE;
			break;
		default:
			break;
	}

	if(reg) {

		data = CA_NE_REG_READ(reg);
		
		if(_24bitsreg) {
			algo->left_rotation = ((data >> 23) & 0x1);
			algo->shift_0_to_7 = ((data >> 20) & 0x7);
			algo->xor_process = (data & 0xFFFFF);
		} else {
			algo->left_rotation = ((data >> 19) & 0x1);
			algo->shift_0_to_7 = ((data >> 16) & 0x7);
			algo->xor_process = (data & 0xFFFF);
		}
		
	}
	
	return AAL_E_OK;
}

ca_status_t aal_l3_glb_cpu_remap_hashsmac_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo)
{
	return _aal_l3_glb_cpu_remap_hash_set(device_id, CPU_LDPID_HASH_SMAC, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashsmac_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo)
{
	return _aal_l3_glb_cpu_remap_hash_get(device_id, CPU_LDPID_HASH_SMAC, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashdmac_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo)
{
	return _aal_l3_glb_cpu_remap_hash_set(device_id, CPU_LDPID_HASH_DMAC, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashdmac_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo)
{
	return _aal_l3_glb_cpu_remap_hash_get(device_id, CPU_LDPID_HASH_DMAC, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl3sip_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo)
{
	return _aal_l3_glb_cpu_remap_hash_set(device_id, CPU_LDPID_HASH_L3SIP, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl3sip_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo)
{
	return _aal_l3_glb_cpu_remap_hash_get(device_id, CPU_LDPID_HASH_L3SIP, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl3dip_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo)
{
	return _aal_l3_glb_cpu_remap_hash_set(device_id, CPU_LDPID_HASH_L3DIP, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl3dip_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo)
{
	return _aal_l3_glb_cpu_remap_hash_get(device_id, CPU_LDPID_HASH_L3DIP, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl4sport_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo)
{
	return _aal_l3_glb_cpu_remap_hash_set(device_id, CPU_LDPID_HASH_L4SPORT, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl4sport_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo)
{
	return _aal_l3_glb_cpu_remap_hash_get(device_id, CPU_LDPID_HASH_L4SPORT, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl4dport_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_algo_t algo)
{
	return _aal_l3_glb_cpu_remap_hash_set(device_id, CPU_LDPID_HASH_L4DPORT, algo);
}

ca_status_t aal_l3_glb_cpu_remap_hashl4dport_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT aal_cpu_remap_hash_algo_t *algo)
{
	return _aal_l3_glb_cpu_remap_hash_get(device_id, CPU_LDPID_HASH_L4DPORT, algo);
}

ca_status_t aal_l3_glb_cpu_remap_dpid_set(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_result_t value0_15,
    CA_IN aal_cpu_remap_dpid_t dpid0_7)
{
	ca_uint32 bitposi= 0;
	L3FE_GLB_LDPID_REMAP_VAL0_t val0;
	L3FE_GLB_LDPID_REMAP_VAL1_t val1;
		
	if ((value0_15 > CPU_LDPID_HASH_RESULT_15) || (dpid0_7 > CPU_LDPID_IDX_7)) {
		return CA_E_PARAM;
	}
	
	val0.wrd = CA_NE_REG_READ(L3FE_GLB_LDPID_REMAP_VAL0);
	val1.wrd = CA_NE_REG_READ(L3FE_GLB_LDPID_REMAP_VAL1);

	if(value0_15 <= 4) {
		/*0...4*/
		bitposi = value0_15 * 3;
		val0.wrd &= ~(0x7 << bitposi);
		val0.wrd |= (dpid0_7 << bitposi);
	}else if(value0_15 <= 9) {
		/*5...9*/
		bitposi = value0_15 * 3 + 1;
		val0.wrd &= ~(0x7 << bitposi);
		val0.wrd |= (dpid0_7 << bitposi);
	}else if(value0_15 <= 14) {
		/*10...14*/
		bitposi = (value0_15-10) * 3;
		val1.wrd &= ~(0x7 << bitposi);
		val1.wrd |= (dpid0_7 << bitposi);
	}else{
		/*15*/
		bitposi = (value0_15-10) * 3 + 1;
		val1.wrd &= ~(0x7 << bitposi);
		val1.wrd |= (dpid0_7 << bitposi);
	}

	CA_NE_REG_WRITE(val0.wrd, L3FE_GLB_LDPID_REMAP_VAL0);
	CA_NE_REG_WRITE(val1.wrd, L3FE_GLB_LDPID_REMAP_VAL1);

	return AAL_E_OK;
}

ca_status_t aal_l3_glb_cpu_remap_dpid_get(
    CA_IN ca_device_id_t device_id,
    CA_IN aal_cpu_remap_hash_result_t value0_15,
    CA_OUT aal_cpu_remap_dpid_t *dpid0_7)
{
	ca_uint32 bitposi= 0;
	L3FE_GLB_LDPID_REMAP_VAL0_t val0;
	L3FE_GLB_LDPID_REMAP_VAL1_t val1;
	
	if ((value0_15 > CPU_LDPID_HASH_RESULT_15) || (dpid0_7 == NULL)) {
		return CA_E_PARAM;
	}

	val0.wrd = CA_NE_REG_READ(L3FE_GLB_LDPID_REMAP_VAL0);
	val1.wrd = CA_NE_REG_READ(L3FE_GLB_LDPID_REMAP_VAL1);

	if(value0_15 <= 4) {
		/*0...4*/
		bitposi = value0_15 * 3;
		*dpid0_7 = (val0.wrd >> bitposi) & 0x7;
	}else if(value0_15 <= 9) {
		/*5...9*/
		bitposi = value0_15 * 3 + 1;
		*dpid0_7 = (val0.wrd >> bitposi) & 0x7;
	}else if(value0_15 <= 14) {
		/*10...14*/
		bitposi = (value0_15-10) * 3;
		*dpid0_7 = (val1.wrd >> bitposi) & 0x7;
	}else{
		/*15*/
		bitposi = (value0_15-10) * 3 + 1;
		*dpid0_7 = (val1.wrd >> bitposi) & 0x7;
	}
	
	return AAL_E_OK;
}

EXPORT_SYMBOL(aal_l3_glb_cpu_remap_cfg_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_cfg_get);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashsmac_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashsmac_get);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashdmac_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashdmac_get);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl3sip_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl3sip_get);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl3dip_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl3dip_get);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl4sport_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl4sport_get);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl4dport_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_hashl4dport_get);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_dpid_set);
EXPORT_SYMBOL(aal_l3_glb_cpu_remap_dpid_get);
  
