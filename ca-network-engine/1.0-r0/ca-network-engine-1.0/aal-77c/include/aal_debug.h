#ifndef __AAL_DEBUG_H__
#define __AAL_DEBUG_H__
#include "util_table.h"
#include "ca_types.h"


ca_status_t aal_debug_headera_get(
    CA_IN ca_device_id_t device_id
);

ca_status_t aal_debug_dropcount_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT ca_uint8_t *val
);

ca_status_t aal_debug_dropcount_set(
    CA_IN ca_device_id_t device_id,
    CA_IN ca_uint8_t val
);

#endif