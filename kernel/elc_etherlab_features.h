/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * EtherLab feature shims for APIs added in EtherLab 1.7.
 *
 * The module is built against one EtherLab header set (and loads against that
 * master only), so feature selection is compile-time: a 1.6.x build compiles
 * the calls out and returns -EOPNOTSUPP if user space asks for a non-default
 * mode. Never silently ignore a requested policy.
 *
 * Feature macros come from ecrt.h:
 *   EC_HAVE_PDO_MODE   -> ecrt_slave_config_pdo_mode(), ec_pdo_mode_t
 *   EC_HAVE_SII_CACHING -> ecrt_master_sii_caching(), ec_sii_caching_fields_t
 *
 * The kernel main file uses only the elc_ecrt_* helpers below; it must not
 * reference an EtherLab 1.7 identifier directly.
 */
#ifndef ELC_ETHERLAB_FEATURES_H
#define ELC_ETHERLAB_FEATURES_H

#include <linux/errno.h>
#include <linux/types.h>

#include <ecrt.h>

#include "elc_ethercat_uapi.h"

#if defined(EC_HAVE_PDO_MODE)

#define ELC_HAVE_PDO_MODE 1

static inline int elc_ecrt_slave_config_pdo_mode(ec_slave_config_t *sc,
						  u8 assign_mode,
						  u8 config_mode)
{
	ec_pdo_mode_t assign;
	ec_pdo_mode_t config;

	if (assign_mode == ELC_PDO_MODE_DEFAULT &&
	    config_mode == ELC_PDO_MODE_DEFAULT)
		return 0;

	if (assign_mode == ELC_PDO_MODE_DEFAULT ||
	    assign_mode == ELC_PDO_MODE_READ_WRITE)
		assign = EC_PDO_MODE_READ_WRITE;
	else if (assign_mode == ELC_PDO_MODE_WRITE_IF_DIFFERENT)
		assign = EC_PDO_MODE_WRITE_IF_DIFFERENT;
	else if (assign_mode == ELC_PDO_MODE_WRITE)
		assign = EC_PDO_MODE_WRITE;
	else if (assign_mode == ELC_PDO_MODE_FIXED)
		assign = EC_PDO_MODE_FIXED;
	else
		return -EINVAL;

	if (config_mode == ELC_PDO_MODE_DEFAULT ||
	    config_mode == ELC_PDO_MODE_READ_WRITE)
		config = EC_PDO_MODE_READ_WRITE;
	else if (config_mode == ELC_PDO_MODE_WRITE_IF_DIFFERENT)
		config = EC_PDO_MODE_WRITE_IF_DIFFERENT;
	else if (config_mode == ELC_PDO_MODE_WRITE)
		config = EC_PDO_MODE_WRITE;
	else if (config_mode == ELC_PDO_MODE_FIXED)
		config = EC_PDO_MODE_FIXED;
	else
		return -EINVAL;

	return ecrt_slave_config_pdo_mode(sc, assign, config);
}

#else /* EtherLab < 1.7 */

#define ELC_HAVE_PDO_MODE 0

static inline int elc_ecrt_slave_config_pdo_mode(ec_slave_config_t *sc,
						  u8 assign_mode,
						  u8 config_mode)
{
	(void)sc;

	if (assign_mode == ELC_PDO_MODE_DEFAULT &&
	    config_mode == ELC_PDO_MODE_DEFAULT)
		return 0;

	return -EOPNOTSUPP;
}

#endif /* EC_HAVE_PDO_MODE */

#if defined(EC_HAVE_SII_CACHING)

#define ELC_HAVE_SII_CACHING 1

static inline int elc_ecrt_master_sii_caching(ec_master_t *master,
					      unsigned int fields)
{
	return ecrt_master_sii_caching(master,
				       (ec_sii_caching_fields_t)fields);
}

#else /* EtherLab < 1.7 */

#define ELC_HAVE_SII_CACHING 0

static inline int elc_ecrt_master_sii_caching(ec_master_t *master,
					      unsigned int fields)
{
	(void)master;

	if (!fields)
		return 0;

	return -EOPNOTSUPP;
}

#endif /* EC_HAVE_SII_CACHING */

#endif /* ELC_ETHERLAB_FEATURES_H */
