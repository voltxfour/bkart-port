#include <string.h>
#include "iop_rpc.h"

#define IOP_RPC_CDVD   0x80000592u
#define IOP_RPC_FILEIO 0x80000401u
#define IOP_RPC_PAD    0x80000100u

void iop_rpc_reset(iop_rpc_state_t *rpc) {
    if (!rpc) {
        return;
    }
    memset(rpc, 0, sizeof(*rpc));
    rpc->pad_buttons = 0xFFFFu;
}

void iop_rpc_set_buttons(iop_rpc_state_t *rpc, uint16_t buttons_active_low) {
    if (!rpc) {
        return;
    }
    rpc->pad_buttons = buttons_active_low;
}

int iop_rpc_dispatch(iop_rpc_state_t *rpc, uint32_t rpc_id, const void *in_buf, uint32_t in_size, void *out_buf, uint32_t out_size) {
    (void)in_buf;
    (void)in_size;
    if (!rpc) {
        return -1;
    }
    rpc->rpc_calls += 1u;
    rpc->last_rpc_id = rpc_id;

    if (out_buf && out_size > 0u) {
        memset(out_buf, 0, (size_t)out_size);
    }

    if (rpc_id == IOP_RPC_CDVD) {
        rpc->cdvd_requests += 1u;
        if (out_buf && out_size >= 4u) {
            uint32_t status = 1u;
            memcpy(out_buf, &status, sizeof(status));
        }
        return 0;
    }

    if (rpc_id == IOP_RPC_FILEIO) {
        if (out_buf && out_size >= 4u) {
            int32_t fd_stub = -1;
            memcpy(out_buf, &fd_stub, sizeof(fd_stub));
        }
        return 0;
    }

    if (rpc_id == IOP_RPC_PAD) {
        rpc->pad_polls += 1u;
        if (out_buf && out_size >= 4u) {
            uint32_t pad_state = (uint32_t)rpc->pad_buttons;
            memcpy(out_buf, &pad_state, sizeof(pad_state));
        }
        return 0;
    }

    rpc->unhandled_rpcs += 1u;
    return 0;
}
