#ifndef IOP_RPC_H
#define IOP_RPC_H

#include <stdint.h>

typedef struct {
    uint64_t rpc_calls;
    uint32_t last_rpc_id;
    uint64_t cdvd_requests;
    uint64_t pad_polls;
    uint64_t unhandled_rpcs;
    uint16_t pad_buttons;
} iop_rpc_state_t;

void iop_rpc_reset(iop_rpc_state_t *rpc);
void iop_rpc_set_buttons(iop_rpc_state_t *rpc, uint16_t buttons_active_low);
int iop_rpc_dispatch(iop_rpc_state_t *rpc, uint32_t rpc_id, const void *in_buf, uint32_t in_size, void *out_buf, uint32_t out_size);

#endif
