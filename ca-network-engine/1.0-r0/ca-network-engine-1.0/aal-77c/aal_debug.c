#include "osal_common.h"
#include "aal_common.h"
#include "util_table.h"
#include <soc/cortina/registers.h>
#include <soc/cortina/cortina-soc.h>
#include "aal_l2_vlan.h"

/*______________________________________________________________________________
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%%  data declaration
%%____________________________________________________________________________*/

/*______________________________________________________________________________
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%%  macro
%%____________________________________________________________________________*/

/*______________________________________________________________________________
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%%  functions
%%____________________________________________________________________________*/

extern int dump_headera_show(struct seq_file *s, void *v);
extern int dump_dropcount_show(struct seq_file *s, void *v);
extern ssize_t dump_dropcount_write(struct file *file, const char __user *buffer, size_t count, loff_t *pos);

ca_status_t aal_debug_headera_get(
    CA_IN ca_device_id_t device_id
)
{
	dump_headera_show(NULL,NULL);
    return CA_E_OK;
}

ca_status_t aal_debug_dropcount_get(
    CA_IN ca_device_id_t device_id,
    CA_OUT ca_uint8_t *val
)
{
	dump_dropcount_show(NULL,NULL);
	*val = 0;
    return CA_E_OK;
}

ca_status_t aal_debug_dropcount_set(
    CA_IN ca_device_id_t device_id,
    CA_IN ca_uint8_t val
)
{
	char buffer[10];

	sprintf(buffer,"%d",val);

	dump_dropcount_write(NULL,buffer,strlen(buffer)+1,NULL);

    return CA_E_OK;
}

#ifdef __KERNEL__
EXPORT_SYMBOL(aal_debug_headera_get);
EXPORT_SYMBOL(aal_debug_dropcount_get);
EXPORT_SYMBOL(aal_debug_dropcount_set);
#endif
