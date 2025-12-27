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
#ifndef __AAL_INIT_H__
#define __AAL_INIT_H__

#include <linux/device.h>
#include "ca_types.h"

ca_status_t aal_init(/*CODEGEN_IGNORE_TAG*/ca_device_id_t device_id, struct device *dev);
void aal_exit(/*CODEGEN_IGNORE_TAG*/void);

#if defined(CONFIG_CORTINA_BOARD_FPGA)
ca_status_t aal_init_debug_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t value1,
	CA_IN ca_uint32_t value2);

ca_status_t aal_init_debug_get(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint32_t  value1,
	CA_OUT ca_uint32_t *value2);
#endif

#endif /* __AAL_INIT_H__ */
