/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * EtherLab private access used by setup-hold.
 *
 * Public ecrt does not export a request-AL API. Setup-hold therefore writes
 * ec_slave_config->slave->requested_state (and clears error_flag), which are
 * EtherLab-internal fields.
 *
 * Two build paths:
 *
 * 1. ETHERLAB_SOURCE points at an EtherLab source tree (normal DKMS layout).
 *    elc_etherlab_layout_check.c is linked into the module and accesses the
 *    private structs directly through elc_etherlab_sc_slave() /
 *    elc_etherlab_slave_request_al(). No offset is used at runtime, so a
 *    layout change in a future EtherLab release cannot silently mis-write.
 *    That unit also asserts the offsets below, so a release whose layout
 *    differs from the constants fails the build instead of shipping a wrong
 *    header-only fallback.
 *
 * 2. Only ecrt.h and Module.symvers are installed (some plant hosts). The
 *    static inline fallback below uses measured offsets for the EtherLab
 *    generation selected by the ecrt.h feature macro introduced in 1.7.
 *
 * Do not change an offset without re-running:
 *   make test-etherlab-layout
 */
#ifndef ELC_ETHERLAB_LAYOUT_H
#define ELC_ETHERLAB_LAYOUT_H

#include <linux/stddef.h>
#include <linux/types.h>

/* AL state values (match ec_slave_state_t / EC_AL_STATE_*). */
#define ELC_EC_SLAVE_STATE_PREOP		0x02
#define ELC_EC_SLAVE_STATE_SAFEOP		0x04
#define ELC_EC_SLAVE_STATE_OP			0x08

/*
 * EtherLab 1.7 added ec_pdo_mode_t fields to ec_slave_config_t before
 * ->slave; EC_HAVE_PDO_MODE is defined by 1.7's ecrt.h and by nothing in
 * 1.6.x. ec_slave_t field offsets used here are unchanged in 1.7.
 *
 * Values below are offsetof()-verified on x86_64 against EtherLab 1.6.9 and
 * 1.7.0. Other LP64 targets share the layout; any build with EtherLab
 * sources verifies the selected value at compile time regardless.
 */
#if defined(EC_HAVE_PDO_MODE)
/* EtherLab 1.7.x. */
#define ELC_EC_SC_SLAVE_OFFSET			48
#else
/* EtherLab 1.6.x. */
#define ELC_EC_SC_SLAVE_OFFSET			40
#endif
#define ELC_EC_SLAVE_REQUESTED_STATE_OFFSET	128
#define ELC_EC_SLAVE_ERROR_FLAG_OFFSET		136

#ifdef ELC_HAVE_ETHERLAB_LAYOUT_CHECK

/* Implemented in elc_etherlab_layout_check.c against the private headers. */
void *elc_etherlab_sc_slave(const ec_slave_config_t *sc);
void elc_etherlab_slave_request_al(void *slave, unsigned int al_state);
void *elc_etherlab_layout_check_anchor(void);

#else /* header-only fallback: measured offsets above */

static inline void *elc_etherlab_sc_slave(const ec_slave_config_t *sc)
{
	if (!sc)
		return NULL;

	return *(void **)((const u8 *)sc + ELC_EC_SC_SLAVE_OFFSET);
}

static inline void elc_etherlab_slave_request_al(void *slave,
						 unsigned int al_state)
{
	if (!slave)
		return;

	*(unsigned int *)((u8 *)slave +
			  ELC_EC_SLAVE_REQUESTED_STATE_OFFSET) = al_state;
	*(unsigned int *)((u8 *)slave + ELC_EC_SLAVE_ERROR_FLAG_OFFSET) = 0;
}

#endif /* ELC_HAVE_ETHERLAB_LAYOUT_CHECK */

#endif /* ELC_ETHERLAB_LAYOUT_H */
