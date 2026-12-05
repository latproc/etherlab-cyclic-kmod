// SPDX-License-Identifier: GPL-2.0-only

#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "elc_ethercat_uapi.h"

static int expect_errno(const char *name, int result, int expected)
{
	if (result == -1 && errno == expected) {
		printf("PASS: %s returned %s\n", name, strerror(expected));
		return 0;
	}

	fprintf(stderr, "FAIL: %s: expected %s, got %s\n", name,
		strerror(expected), result == -1 ? strerror(errno) : "success");
	return 1;
}

int main(int argc, char **argv)
{
	const char *device = "/dev/elc_ethercat0";
	struct elc_slave_info slave;
	struct elc_capabilities capabilities = {
		.struct_size = sizeof(capabilities),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_input_history_config history_config = {
		.struct_size = sizeof(history_config),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_input_history_record history_record;
	uint8_t history_data[8];
	struct elc_input_history_batch history_batch = {
		.struct_size = sizeof(history_batch),
		.api_major = ELC_API_VERSION_MAJOR,
		.records_ptr = (uintptr_t)&history_record,
		.data_ptr = (uintptr_t)history_data,
		.max_records = 1,
		.data_capacity = sizeof(history_data),
	};
	struct elc_setup_begin begin = {
		.struct_size = sizeof(begin),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_setup_sdo setup_sdo = {
		.struct_size = sizeof(setup_sdo),
		.api_major = ELC_API_VERSION_MAJOR,
		.sequence = 1,
		.position = 0,
		.index = 0x2000,
		.subindex = 0,
		.type = ELC_SDO_U8,
		.data_len = 1,
		.data = { 0 },
	};
	struct elc_setup_apply apply = {
		.struct_size = sizeof(apply),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_sdo_upload upload = {
		.struct_size = sizeof(upload),
		.api_major = ELC_API_VERSION_MAJOR,
		.position = 0,
		.index = 0x2000,
		.subindex = 0,
	};
	struct elc_config_begin config_begin = {
		.struct_size = sizeof(config_begin),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_config_slave config_slave = {
		.struct_size = sizeof(config_slave),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 1,
		.position = 123,
		.vendor_id = 1,
		.product_code = 1,
	};
	struct elc_config_slave second_config_slave = {
		.struct_size = sizeof(second_config_slave),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 2,
		.position = 124,
		.vendor_id = 1,
		.product_code = 1,
	};
	struct elc_config_pdo_mode pdo_mode = {
		.struct_size = sizeof(pdo_mode),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 1,
		.assign_mode = ELC_PDO_MODE_WRITE_IF_DIFFERENT,
		.config_mode = ELC_PDO_MODE_WRITE_IF_DIFFERENT,
	};
	struct elc_config_sync config_sync = {
		.struct_size = sizeof(config_sync),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 2,
		.slave_config_id = 1,
		.sync_index = 2,
		.direction = ELC_DIR_OUTPUT,
		.watchdog_mode = ELC_WD_DEFAULT,
	};
	struct elc_config_pdo config_pdo = {
		.struct_size = sizeof(config_pdo),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 3,
		.sync_config_id = 2,
		.pdo_index = 0x1600,
	};
	struct elc_config_entry config_entry = {
		.struct_size = sizeof(config_entry),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 4,
		.pdo_config_id = 3,
		.entry_id = 1001,
		.index = 0x6040,
		.bit_length = 16,
	};
	struct elc_config_entry config_padding = {
		.struct_size = sizeof(config_padding),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 6,
		.pdo_config_id = 3,
		.entry_id = 0,
		.index = 0,
		.subindex = 0,
		.bit_length = 8,
	};
	struct elc_config_dc config_dc = {
		.struct_size = sizeof(config_dc),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 5,
		.slave_config_id = 1,
		.assign_activate = 0x0300,
		.sync0_cycle_ns = 1000000,
	};
	struct elc_config_dc_policy dc_policy = {
		.struct_size = sizeof(dc_policy),
		.api_major = ELC_API_VERSION_MAJOR,
		.reference_mode = ELC_DC_REFERENCE_EXPLICIT,
		.reference_slave_config_id = 1,
	};
	struct elc_config_domain config_domain = {
		.struct_size = sizeof(config_domain),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 10,
	};
	struct elc_config_domain_assignment domain_assignment = {
		.struct_size = sizeof(domain_assignment),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 11,
		.slave_config_id = 1,
		.domain_config_id = 10,
	};
	struct elc_config_validate config_validate = {
		.struct_size = sizeof(config_validate),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_config_apply config_apply = {
		.struct_size = sizeof(config_apply),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_domain_create domain_create = {
		.struct_size = sizeof(domain_create),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_entry_offset entry_offset = {
		.struct_size = sizeof(entry_offset),
		.api_major = ELC_API_VERSION_MAJOR,
		.entry_id = 1001,
	};
	struct elc_cycle_activate cycle_activate = {
		.struct_size = sizeof(cycle_activate),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_cycle_status cycle_status = {
		.struct_size = sizeof(cycle_status),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_cycle_info cycle_info = {
		.struct_size = sizeof(cycle_info),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_cycle_wait cycle_wait = {
		.struct_size = sizeof(cycle_wait),
		.api_major = ELC_API_VERSION_MAJOR,
		.timeout_ms = 1,
	};
	struct elc_cycle_period_update period_update = {
		.struct_size = sizeof(period_update),
		.api_major = ELC_API_VERSION_MAJOR,
		.cycle_period_ns = 1000000,
	};
	struct elc_cycle_deactivate cycle_deactivate = {
		.struct_size = sizeof(cycle_deactivate),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_dc_status dc_status = {
		.struct_size = sizeof(dc_status),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_io_status io_status = {
		.struct_size = sizeof(io_status),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_config_slave_status slave_status = {
		.struct_size = sizeof(slave_status),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_id = 1,
	};
	struct elc_domain_status domain_status = {
		.struct_size = sizeof(domain_status),
		.api_major = ELC_API_VERSION_MAJOR,
		.domain_config_id = UINT32_MAX,
	};
	uint8_t snapshot_byte;
	struct elc_input_snapshot snapshot = {
		.struct_size = sizeof(snapshot),
		.api_major = ELC_API_VERSION_MAJOR,
		.data_ptr = (uintptr_t)&snapshot_byte,
		.data_capacity = sizeof(snapshot_byte),
	};
	struct elc_output_publish output = {
		.struct_size = sizeof(output),
		.api_major = ELC_API_VERSION_MAJOR,
		.data_ptr = (uintptr_t)&snapshot_byte,
		.mask_ptr = (uintptr_t)&snapshot_byte,
		.data_size = sizeof(snapshot_byte),
		.config_generation = 1,
	};
	struct elc_output_arm arm = {
		.struct_size = sizeof(arm),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_generation = 1,
		.output_sequence = 1,
	};
	struct elc_output_disarm disarm = {
		.struct_size = sizeof(disarm),
		.api_major = ELC_API_VERSION_MAJOR,
		.config_generation = 1,
	};
	struct elc_output_lease_config lease_config = {
		.struct_size = sizeof(lease_config),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_output_lease_renew lease_renew = {
		.struct_size = sizeof(lease_renew),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	struct elc_output_lease_status lease_status = {
		.struct_size = sizeof(lease_status),
		.api_major = ELC_API_VERSION_MAJOR,
	};
	unsigned long unknown_ioctl = _IO(ELC_IOC_MAGIC, 0x7f);
	int failures = 0;
	int second_fd;
	int fd;

	if (argc > 2) {
		fprintf(stderr, "usage: %s [device]\n", argv[0]);
		return 2;
	}
	if (argc == 2)
		device = argv[1];

	fd = open(device, O_RDWR | O_CLOEXEC);
	if (fd < 0) {
		fprintf(stderr, "elc_abi_test: cannot open %s: %s\n",
			device, strerror(errno));
		return 1;
	}

	errno = 0;
	second_fd = open(device, O_RDWR | O_CLOEXEC);
	failures += expect_errno("second control open", second_fd, EBUSY);
	if (second_fd >= 0)
		close(second_fd);

	errno = 0;
	failures += expect_errno("unknown ioctl",
				 ioctl(fd, unknown_ioctl, NULL), ENOTTY);

	capabilities.reserved0 = 1;
	errno = 0;
	failures += expect_errno("capabilities reserved field",
				 ioctl(fd, ELC_IOC_GET_CAPABILITIES,
				       &capabilities), EINVAL);
	capabilities.reserved0 = 0;
	if (ioctl(fd, ELC_IOC_GET_CAPABILITIES, &capabilities) < 0) {
		fprintf(stderr, "FAIL: capabilities query: %s\n",
			strerror(errno));
		failures++;
	} else {
		const uint64_t required =
			ELC_CAP_COHERENT_PROCESS_IMAGE |
			ELC_CAP_CYCLE_TIMING | ELC_CAP_CYCLE_WAIT |
			ELC_CAP_DC_DIAGNOSTICS |
			ELC_CAP_OUTPUT_LEASE |
			ELC_CAP_OUTPUT_LEASE_PUBLISH_RENEW |
			ELC_CAP_CYCLE_PERIOD_UPDATE |
			ELC_CAP_INPUT_HISTORY |
			ELC_CAP_DOMAIN_OUTPUT_AUTHORITY |
			ELC_CAP_SETUP_HOLD;

		if ((capabilities.capabilities & required) != required) {
			fprintf(stderr,
				"FAIL: required capability bits missing\n");
			failures++;
		} else {
			printf("PASS: API 0.20 required capabilities reported\n");
		}
		/* EtherLab-1.7 builds add these; older builds must not. */
		printf("INFO: EtherLab 1.7 features: pdo_mode=%s sii_caching=%s\n",
		       capabilities.capabilities & ELC_CAP_PDO_MODE ?
			       "yes" : "no",
		       capabilities.capabilities & ELC_CAP_SII_CACHING ?
			       "yes" : "no");
	}

	cycle_info.flags = 1;
	errno = 0;
	failures += expect_errno("cycle info flags",
				 ioctl(fd, ELC_IOC_CYCLE_GET_INFO,
				       &cycle_info), EINVAL);
	cycle_info.flags = 0;
	if (ioctl(fd, ELC_IOC_CYCLE_GET_INFO, &cycle_info) < 0) {
		fprintf(stderr, "FAIL: inactive cycle info: %s\n",
			strerror(errno));
		failures++;
	} else {
		printf("PASS: inactive cycle info is available\n");
	}

	cycle_wait.flags = 1;
	errno = 0;
	failures += expect_errno("cycle wait flags",
				 ioctl(fd, ELC_IOC_CYCLE_WAIT, &cycle_wait),
				 EINVAL);
	cycle_wait.flags = 0;
	cycle_wait.timeout_ms = ELC_CYCLE_WAIT_TIMEOUT_MAX_MS + 1U;
	errno = 0;
	failures += expect_errno("cycle wait timeout limit",
				 ioctl(fd, ELC_IOC_CYCLE_WAIT, &cycle_wait),
				 EINVAL);
	cycle_wait.timeout_ms = 1;
	errno = 0;
	failures += expect_errno("inactive cycle wait",
				 ioctl(fd, ELC_IOC_CYCLE_WAIT, &cycle_wait),
				 EINVAL);
	period_update.flags = 1;
	errno = 0;
	failures += expect_errno(
		"cycle period update flags",
		ioctl(fd, ELC_IOC_CYCLE_SET_PERIOD, &period_update),
		EINVAL);
	period_update.flags = 0;
	period_update.cycle_period_ns = ELC_CYCLE_PERIOD_MIN_NS - 1U;
	errno = 0;
	failures += expect_errno(
		"cycle period update below minimum",
		ioctl(fd, ELC_IOC_CYCLE_SET_PERIOD, &period_update),
		EINVAL);
	period_update.cycle_period_ns = 1000000;
	period_update.applied_period_ns = 1;
	errno = 0;
	failures += expect_errno(
		"cycle period update output fields",
		ioctl(fd, ELC_IOC_CYCLE_SET_PERIOD, &period_update),
		EINVAL);
	period_update.applied_period_ns = 0;
	errno = 0;
	failures += expect_errno(
		"inactive cycle period update",
		ioctl(fd, ELC_IOC_CYCLE_SET_PERIOD, &period_update),
		EINVAL);

	memset(&slave, 0, sizeof(slave));
	slave.struct_size = sizeof(slave) - 1;
	slave.api_major = ELC_API_VERSION_MAJOR;
	errno = 0;
	failures += expect_errno("short slave structure",
				 ioctl(fd, ELC_IOC_GET_SLAVE_INFO, &slave),
				 EINVAL);

	memset(&slave, 0, sizeof(slave));
	slave.struct_size = sizeof(slave);
	slave.api_major = ELC_API_VERSION_MAJOR + 1;
	errno = 0;
	failures += expect_errno("wrong API major",
				 ioctl(fd, ELC_IOC_GET_SLAVE_INFO, &slave),
				 EPROTONOSUPPORT);

	memset(&slave, 0, sizeof(slave));
	slave.struct_size = sizeof(slave);
	slave.api_major = ELC_API_VERSION_MAJOR;
	slave.position = UINT16_MAX;
	errno = 0;
	failures += expect_errno("invalid slave position",
				 ioctl(fd, ELC_IOC_GET_SLAVE_INFO, &slave),
				 ENOENT);

	errno = 0;
	failures += expect_errno("setup add before begin",
				 ioctl(fd, ELC_IOC_SETUP_ADD_SDO,
				       &setup_sdo),
				 EINVAL);

	begin.reserved = 1;
	errno = 0;
	failures += expect_errno("setup begin reserved field",
				 ioctl(fd, ELC_IOC_SETUP_BEGIN, &begin),
				 EINVAL);
	begin.reserved = 0;
	if (ioctl(fd, ELC_IOC_SETUP_BEGIN, &begin) < 0) {
		fprintf(stderr, "FAIL: setup begin: %s\n", strerror(errno));
		failures++;
	}

	setup_sdo.data_len = 2;
	errno = 0;
	failures += expect_errno("setup scalar length mismatch",
				 ioctl(fd, ELC_IOC_SETUP_ADD_SDO,
				       &setup_sdo),
				 EINVAL);
	setup_sdo.data_len = 1;

	if (ioctl(fd, ELC_IOC_SETUP_ADD_SDO, &setup_sdo) < 0) {
		fprintf(stderr, "FAIL: valid setup add: %s\n", strerror(errno));
		failures++;
	}

	errno = 0;
	failures += expect_errno("duplicate setup sequence",
				 ioctl(fd, ELC_IOC_SETUP_ADD_SDO,
				       &setup_sdo),
				 EEXIST);

	begin.reserved = 1;
	errno = 0;
	failures += expect_errno("setup reset reserved field",
				 ioctl(fd, ELC_IOC_SETUP_RESET, &begin),
				 EINVAL);
	begin.reserved = 0;
	if (ioctl(fd, ELC_IOC_SETUP_RESET, &begin) < 0) {
		fprintf(stderr, "FAIL: setup reset: %s\n", strerror(errno));
		failures++;
	}

	apply.reserved0[0] = 1;
	errno = 0;
	failures += expect_errno("setup apply reserved field",
				 ioctl(fd, ELC_IOC_SETUP_APPLY, &apply),
				 EINVAL);
	apply.reserved0[0] = 0;
	errno = 0;
	failures += expect_errno("apply empty setup batch",
				 ioctl(fd, ELC_IOC_SETUP_APPLY, &apply),
				 EINVAL);

	upload.reserved0 = 1;
	errno = 0;
	failures += expect_errno("SDO upload reserved field",
				 ioctl(fd, ELC_IOC_SDO_UPLOAD, &upload),
				 EINVAL);
	upload.reserved0 = 0;
	errno = 0;
	failures += expect_errno("zero-length SDO upload",
				 ioctl(fd, ELC_IOC_SDO_UPLOAD, &upload),
				 EINVAL);

	upload.requested_len = 1;
	upload.index = 0;
	errno = 0;
	failures += expect_errno("zero-index SDO upload",
				 ioctl(fd, ELC_IOC_SDO_UPLOAD, &upload),
				 EINVAL);

	errno = 0;
	failures += expect_errno("config add before begin",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE,
				       &config_slave),
				 EINVAL);
	errno = 0;
	failures += expect_errno("DC add before begin",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DC,
				       &config_dc),
				 EINVAL);
	errno = 0;
	failures += expect_errno("domain add before begin",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN,
				       &config_domain),
				 EINVAL);
	errno = 0;
	failures += expect_errno("domain assignment before begin",
				 ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
				       &domain_assignment),
				 EINVAL);
	errno = 0;
	failures += expect_errno("pdo mode before begin",
				 ioctl(fd, ELC_IOC_CONFIG_SET_PDO_MODE,
				       &pdo_mode),
				 EINVAL);

	config_begin.reserved = 1;
	errno = 0;
	failures += expect_errno("config begin reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_BEGIN,
				       &config_begin),
				 EINVAL);
	config_begin.reserved = 0;
	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0) {
		fprintf(stderr, "FAIL: config begin: %s\n", strerror(errno));
		failures++;
	}
	config_domain.struct_size--;
	errno = 0;
	failures += expect_errno("short domain structure",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN,
				       &config_domain),
				 EINVAL);
	config_domain.struct_size = sizeof(config_domain);
	config_domain.api_major++;
	errno = 0;
	failures += expect_errno("wrong domain API major",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN,
				       &config_domain),
				 EPROTONOSUPPORT);
	config_domain.api_major = ELC_API_VERSION_MAJOR;
	config_domain.config_id = 0;
	errno = 0;
	failures += expect_errno("domain with zero config ID",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN,
				       &config_domain),
				 EINVAL);
	config_domain.config_id = 10;
	config_domain.reserved = 1;
	errno = 0;
	failures += expect_errno("domain with nonzero reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN,
				       &config_domain),
				 EINVAL);
	config_domain.reserved = 0;
	domain_assignment.config_id = 0;
	errno = 0;
	failures += expect_errno("assignment with zero config ID",
				 ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
				       &domain_assignment),
				 EINVAL);
	domain_assignment.config_id = 11;
	domain_assignment.slave_config_id = 0;
	errno = 0;
	failures += expect_errno("assignment with zero slave ID",
				 ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
				       &domain_assignment),
				 EINVAL);
	domain_assignment.slave_config_id = 1;
	domain_assignment.domain_config_id = 0;
	errno = 0;
	failures += expect_errno("assignment with zero domain ID",
				 ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
				       &domain_assignment),
				 EINVAL);
	domain_assignment.domain_config_id = 10;
	config_padding.index = 1;
	errno = 0;
	failures += expect_errno("padding with nonzero object index",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_ENTRY,
				       &config_padding),
				 EINVAL);
	config_padding.index = 0;
	config_padding.entry_id = 1;
	errno = 0;
	failures += expect_errno("zero object with registered entry ID",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_ENTRY,
				       &config_padding),
				 EINVAL);
	config_padding.entry_id = 0;
	config_slave.revision_number = 1;
	errno = 0;
	failures += expect_errno("unsupported revision constraint",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE,
				       &config_slave),
				 EINVAL);
	config_slave.revision_number = 0;
	config_slave.flags = 1;
	errno = 0;
	failures += expect_errno("config slave unsupported flags",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE,
				       &config_slave),
				 EINVAL);
	config_slave.flags = 0;
	if (ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0) {
		fprintf(stderr, "FAIL: valid config slave: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("duplicate config slave ID",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE,
				       &config_slave),
				 EEXIST);
	pdo_mode.config_id = 99;
	errno = 0;
	failures += expect_errno("pdo mode unknown slave",
				 ioctl(fd, ELC_IOC_CONFIG_SET_PDO_MODE,
				       &pdo_mode),
				 ENOENT);
	pdo_mode.config_id = 1;
	pdo_mode.reserved = 1;
	errno = 0;
	failures += expect_errno("pdo mode reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_SET_PDO_MODE,
				       &pdo_mode),
				 EINVAL);
	pdo_mode.reserved = 0;
	pdo_mode.assign_mode = ELC_PDO_MODE_MAX + 1;
	errno = 0;
	failures += expect_errno("pdo mode invalid assignment mode",
				 ioctl(fd, ELC_IOC_CONFIG_SET_PDO_MODE,
				       &pdo_mode),
				 EINVAL);
	pdo_mode.assign_mode = ELC_PDO_MODE_WRITE_IF_DIFFERENT;
	if (capabilities.capabilities & ELC_CAP_PDO_MODE) {
		if (ioctl(fd, ELC_IOC_CONFIG_SET_PDO_MODE, &pdo_mode) < 0) {
			fprintf(stderr, "FAIL: valid pdo mode: %s\n",
				strerror(errno));
			failures++;
		}
	} else {
		errno = 0;
		failures += expect_errno("pdo mode without EtherLab 1.7",
					 ioctl(fd,
					       ELC_IOC_CONFIG_SET_PDO_MODE,
					       &pdo_mode),
					 EOPNOTSUPP);
		pdo_mode.assign_mode = ELC_PDO_MODE_DEFAULT;
		pdo_mode.config_mode = ELC_PDO_MODE_DEFAULT;
		if (ioctl(fd, ELC_IOC_CONFIG_SET_PDO_MODE, &pdo_mode) < 0) {
			fprintf(stderr, "FAIL: default pdo mode: %s\n",
				strerror(errno));
			failures++;
		}
	}
	config_dc.assign_activate = 0;
	errno = 0;
	failures += expect_errno("zero DC AssignActivate",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DC,
				       &config_dc),
				 EINVAL);
	config_dc.assign_activate = 0x0300;
	config_dc.sync0_cycle_ns = 0;
	errno = 0;
	failures += expect_errno("zero DC SYNC0 cycle",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DC,
				       &config_dc),
				 EINVAL);
	config_dc.sync0_cycle_ns = 1000000;
	dc_policy.reference_slave_config_id = 0;
	errno = 0;
	failures += expect_errno("explicit DC reference without slave",
				 ioctl(fd, ELC_IOC_CONFIG_SET_DC_POLICY,
				       &dc_policy),
				 EINVAL);
	dc_policy.reference_slave_config_id = 1;
	config_sync.reserved = 1;
	errno = 0;
	failures += expect_errno("config sync reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_SYNC,
				       &config_sync),
				 EINVAL);
	config_sync.reserved = 0;
	config_pdo.reserved = 1;
	errno = 0;
	failures += expect_errno("config PDO reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_PDO,
				       &config_pdo),
				 EINVAL);
	config_pdo.reserved = 0;
	config_dc.reserved0 = 1;
	errno = 0;
	failures += expect_errno("config DC reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DC,
				       &config_dc),
				 EINVAL);
	config_dc.reserved0 = 0;
	config_dc.flags = 1;
	errno = 0;
	failures += expect_errno("config DC unsupported flags",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DC,
				       &config_dc),
				 EINVAL);
	config_dc.flags = 0;
	dc_policy.reserved0[0] = 1;
	errno = 0;
	failures += expect_errno("DC policy reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_SET_DC_POLICY,
				       &dc_policy),
				 EINVAL);
	dc_policy.reserved0[0] = 0;
	dc_policy.flags = 1;
	errno = 0;
	failures += expect_errno("DC policy unsupported flags",
				 ioctl(fd, ELC_IOC_CONFIG_SET_DC_POLICY,
				       &dc_policy),
				 EINVAL);
	dc_policy.flags = 0;

	config_sync.slave_config_id = 99;
	if (ioctl(fd, ELC_IOC_CONFIG_ADD_SYNC, &config_sync) < 0) {
		fprintf(stderr, "FAIL: add orphan config sync: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("validate orphan config sync",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 ENOENT);

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0) {
		fprintf(stderr, "FAIL: restart DC config transaction: %s\n",
			strerror(errno));
		failures++;
	}
	config_dc.slave_config_id = 99;
	if (ioctl(fd, ELC_IOC_CONFIG_ADD_DC, &config_dc) < 0) {
		fprintf(stderr, "FAIL: add orphan DC record: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("validate orphan DC record",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 ENOENT);
	config_dc.slave_config_id = config_slave.config_id;

	config_domain.flags = 1;
	errno = 0;
	failures += expect_errno("domain with unsupported flags",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN,
				       &config_domain),
				 EINVAL);
	config_domain.flags = 0;
	domain_assignment.flags = 1;
	errno = 0;
	failures += expect_errno("domain assignment with unsupported flags",
				 ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
				       &domain_assignment),
				 EINVAL);
	domain_assignment.flags = 0;

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN, &config_domain) < 0) {
		fprintf(stderr, "FAIL: start duplicate domain config: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("duplicate domain config ID",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN,
				       &config_domain),
				 EEXIST);

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN, &config_domain) < 0) {
		fprintf(stderr, "FAIL: start unassigned domain config: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("explicit domain without assignment",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 EINVAL);

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN, &config_domain) < 0) {
		fprintf(stderr, "FAIL: start unknown domain assignment: %s\n",
			strerror(errno));
		failures++;
	}
	domain_assignment.domain_config_id = 99;
	if (ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
		  &domain_assignment) < 0) {
		fprintf(stderr, "FAIL: add unknown domain assignment: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("assignment to unknown domain",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 ENOENT);
	domain_assignment.domain_config_id = config_domain.config_id;

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN, &config_domain) < 0) {
		fprintf(stderr, "FAIL: start unknown slave assignment: %s\n",
			strerror(errno));
		failures++;
	}
	domain_assignment.slave_config_id = 99;
	if (ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
		  &domain_assignment) < 0) {
		fprintf(stderr, "FAIL: add unknown slave assignment: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("assignment for unknown slave",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 ENOENT);
	domain_assignment.slave_config_id = config_slave.config_id;

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE,
		  &second_config_slave) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN, &config_domain) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
		  &domain_assignment) < 0) {
		fprintf(stderr, "FAIL: start missing slave assignment: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("configured slave without assignment",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 ENOENT);

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_DOMAIN, &config_domain) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
		  &domain_assignment) < 0) {
		fprintf(stderr, "FAIL: start duplicate assignment config: %s\n",
			strerror(errno));
		failures++;
	}
	domain_assignment.config_id++;
	if (ioctl(fd, ELC_IOC_CONFIG_ASSIGN_DOMAIN,
		  &domain_assignment) < 0) {
		fprintf(stderr, "FAIL: add duplicate slave assignment: %s\n",
			strerror(errno));
		failures++;
	}
	errno = 0;
	failures += expect_errno("duplicate slave domain assignment",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 EEXIST);
	domain_assignment.config_id--;

	if (ioctl(fd, ELC_IOC_CONFIG_BEGIN, &config_begin) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_SLAVE, &config_slave) < 0) {
		fprintf(stderr, "FAIL: restart config transaction: %s\n",
			strerror(errno));
		failures++;
	}
	config_sync.slave_config_id = config_slave.config_id;
	if (ioctl(fd, ELC_IOC_CONFIG_ADD_SYNC, &config_sync) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_PDO, &config_pdo) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_ENTRY, &config_padding) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_ENTRY, &config_entry) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_ADD_DC, &config_dc) < 0 ||
	    ioctl(fd, ELC_IOC_CONFIG_SET_DC_POLICY, &dc_policy) < 0) {
		fprintf(stderr, "FAIL: add valid config hierarchy: %s\n",
			strerror(errno));
		failures++;
	}
	memset(&config_validate, 0, sizeof(config_validate));
	config_validate.struct_size = sizeof(config_validate);
	config_validate.api_major = ELC_API_VERSION_MAJOR;
	config_validate.reserved = 1;
	errno = 0;
	failures += expect_errno("config validate reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_VALIDATE,
				       &config_validate),
				 EINVAL);
	config_validate.reserved = 0;
	if (ioctl(fd, ELC_IOC_CONFIG_VALIDATE, &config_validate) < 0) {
		fprintf(stderr, "FAIL: validate config hierarchy: %s\n",
			strerror(errno));
		failures++;
	} else if (config_validate.slave_count != 1 ||
		   config_validate.sync_count != 1 ||
		   config_validate.pdo_count != 1 ||
		   config_validate.entry_count != 2) {
		fprintf(stderr, "FAIL: validated config counts are incorrect\n");
		failures++;
	} else {
		printf("PASS: valid config hierarchy with padding accepted\n");
	}
	errno = 0;
	failures += expect_errno("config mutation after validation",
				 ioctl(fd, ELC_IOC_CONFIG_ADD_ENTRY,
				       &config_entry),
				 EINVAL);

	config_apply.reserved0[0] = 1;
	errno = 0;
	failures += expect_errno("config apply reserved field",
				 ioctl(fd, ELC_IOC_CONFIG_APPLY,
				       &config_apply),
				 EINVAL);
	config_apply.reserved0[0] = 0;
	if (ioctl(fd, ELC_IOC_CONFIG_APPLY, &config_apply) < 0) {
		fprintf(stderr,
			"FAIL: apply config hierarchy: %s; kind=%u id=%" PRIu32
			"\n",
			strerror(errno), config_apply.failed_object_kind,
			config_apply.failed_config_id);
		failures++;
	} else {
		printf("PASS: validated config hierarchy applied to EtherLab\n");
	}
	errno = 0;
	failures += expect_errno("duplicate config apply",
				 ioctl(fd, ELC_IOC_CONFIG_APPLY,
				       &config_apply),
				 EINVAL);
	errno = 0;
	failures += expect_errno("config begin after apply",
				 ioctl(fd, ELC_IOC_CONFIG_BEGIN,
				       &config_begin),
				 EBUSY);

	domain_create.reserved = 1;
	errno = 0;
	failures += expect_errno("domain create reserved field",
				 ioctl(fd, ELC_IOC_DOMAIN_CREATE,
				       &domain_create),
				 EINVAL);
	domain_create.reserved = 0;
	if (ioctl(fd, ELC_IOC_DOMAIN_CREATE, &domain_create) < 0) {
		fprintf(stderr,
			"FAIL: create domain: %s; config id=%" PRIu32 "\n",
			strerror(errno), domain_create.failed_config_id);
		failures++;
	} else if (domain_create.entry_count != 1) {
		fprintf(stderr, "FAIL: domain registered incorrect entry count\n");
		failures++;
	} else {
		printf("PASS: domain created with one registered entry\n");
	}
	entry_offset.reserved[0] = 1;
	errno = 0;
	failures += expect_errno("entry offset reserved field",
				 ioctl(fd, ELC_IOC_GET_ENTRY_OFFSET,
				       &entry_offset),
				 EINVAL);
	entry_offset.reserved[0] = 0;
	if (ioctl(fd, ELC_IOC_GET_ENTRY_OFFSET, &entry_offset) < 0) {
		fprintf(stderr, "FAIL: get entry offset: %s\n", strerror(errno));
		failures++;
	} else if (entry_offset.global_offset != 1 ||
		   entry_offset.bit_position != 0 ||
		   entry_offset.bit_length != 16) {
		fprintf(stderr,
			"FAIL: unexpected entry mapping offset=%" PRIu32
			" bit=%u length=%u\n",
			entry_offset.global_offset, entry_offset.bit_position,
			entry_offset.bit_length);
		failures++;
	} else {
		printf("PASS: padding skipped and stable entry ID resolved\n");
	}
	entry_offset.entry_id = 9999;
	errno = 0;
	failures += expect_errno("unknown entry ID",
				 ioctl(fd, ELC_IOC_GET_ENTRY_OFFSET,
				       &entry_offset),
				 ENOENT);
	errno = 0;
	failures += expect_errno("duplicate domain create",
				 ioctl(fd, ELC_IOC_DOMAIN_CREATE,
				       &domain_create),
				 EINVAL);

	cycle_status.reserved0[0] = 1;
	errno = 0;
	failures += expect_errno("cycle status reserved field",
				 ioctl(fd, ELC_IOC_CYCLE_GET_STATUS,
				       &cycle_status),
				 EINVAL);
	cycle_status.reserved0[0] = 0;
	if (ioctl(fd, ELC_IOC_CYCLE_GET_STATUS, &cycle_status) < 0) {
		fprintf(stderr, "FAIL: get inactive cycle status: %s\n",
			strerror(errno));
		failures++;
	} else if (cycle_status.active || cycle_status.cycle_count) {
		fprintf(stderr, "FAIL: initial cycle status is not inactive\n");
		failures++;
	} else {
		printf("PASS: initial cycle status is inactive\n");
	}
	cycle_deactivate.reserved = 1;
	errno = 0;
	failures += expect_errno("cycle deactivate reserved field",
				 ioctl(fd, ELC_IOC_CYCLE_DEACTIVATE,
				       &cycle_deactivate),
				 EINVAL);
	cycle_deactivate.reserved = 0;
	errno = 0;
	failures += expect_errno("deactivate inactive cycle",
				 ioctl(fd, ELC_IOC_CYCLE_DEACTIVATE,
				       &cycle_deactivate),
				 EINVAL);
	dc_status.reserved0 = 1;
	errno = 0;
	failures += expect_errno("DC status reserved field",
				 ioctl(fd, ELC_IOC_CYCLE_GET_DC_STATUS,
				       &dc_status),
				 EINVAL);
	dc_status.reserved0 = 0;
	if (ioctl(fd, ELC_IOC_CYCLE_GET_DC_STATUS, &dc_status) < 0) {
		fprintf(stderr, "FAIL: get inactive DC status: %s\n",
			strerror(errno));
		failures++;
	} else if (!dc_status.enabled || dc_status.reference_valid ||
		   dc_status.monitor_pending ||
		   dc_status.reference_read_error_count ||
		   dc_status.monitor_success_count) {
		fprintf(stderr, "FAIL: initial DC status is inconsistent\n");
		failures++;
	} else {
		printf("PASS: configured inactive DC status is clean\n");
	}
	io_status.reserved0 = 1;
	errno = 0;
	failures += expect_errno("IO status reserved field",
				 ioctl(fd, ELC_IOC_GET_IO_STATUS,
				       &io_status),
				 EINVAL);
	io_status.reserved0 = 0;
	if (ioctl(fd, ELC_IOC_GET_IO_STATUS, &io_status) < 0) {
		fprintf(stderr, "FAIL: get inactive IO status: %s\n",
			strerror(errno));
		failures++;
	} else if (!io_status.config_generation ||
		   io_status.bus_healthy || io_status.outputs_armed ||
		   io_status.rearm_required || io_status.fault_count ||
		   io_status.configured_slave_count != 1) {
		fprintf(stderr, "FAIL: initial IO status is inconsistent\n");
		failures++;
	} else {
		printf("PASS: generation-bound inactive IO status is clean\n");
	}
	history_config.config_generation = io_status.config_generation;
	history_config.flags = 1;
	errno = 0;
	failures += expect_errno("input history config flags",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_INPUT_HISTORY,
				       &history_config),
				 EINVAL);
	history_config.flags = 0;
	history_config.depth = ELC_INPUT_HISTORY_DEPTH_MAX + 1U;
	errno = 0;
	failures += expect_errno("input history depth limit",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_INPUT_HISTORY,
				       &history_config),
				 EINVAL);
	history_config.depth = 1;
	history_config.configured_depth = 1;
	errno = 0;
	failures += expect_errno("input history output field",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_INPUT_HISTORY,
				       &history_config),
				 EINVAL);
	history_config.configured_depth = 0;
	history_config.config_generation++;
	errno = 0;
	failures += expect_errno("stale input history configuration",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_INPUT_HISTORY,
				       &history_config),
				 ESTALE);
	history_config.config_generation = io_status.config_generation;
	if (ioctl(fd, ELC_IOC_CONFIGURE_INPUT_HISTORY,
		  &history_config) < 0 ||
	    history_config.configured_depth != 1) {
		fprintf(stderr, "FAIL: configure inactive input history: %s\n",
			strerror(errno));
		failures++;
	} else {
		printf("PASS: configured one-record input history\n");
	}
	history_batch.config_generation = io_status.config_generation;
	history_batch.flags = 1;
	errno = 0;
	failures += expect_errno("input history batch flags",
				 ioctl(fd,
				       ELC_IOC_GET_INPUT_HISTORY_BATCH,
				       &history_batch),
				 EINVAL);
	history_batch.flags = 0;
	history_batch.max_records = 0;
	errno = 0;
	failures += expect_errno("input history zero batch",
				 ioctl(fd,
				       ELC_IOC_GET_INPUT_HISTORY_BATCH,
				       &history_batch),
				 EINVAL);
	history_batch.max_records = 1;
	errno = 0;
	failures += expect_errno("input history batch while inactive",
				 ioctl(fd,
				       ELC_IOC_GET_INPUT_HISTORY_BATCH,
				       &history_batch),
				 EINVAL);
	lease_config.config_generation = io_status.config_generation;
	lease_config.reserved1 = 1;
	errno = 0;
	failures += expect_errno("output lease config reserved1",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_OUTPUT_LEASE,
				       &lease_config),
				 EINVAL);
	lease_config.reserved1 = 0;
	lease_config.cycle_budget = ELC_OUTPUT_LEASE_CYCLES_MAX + 1U;
	errno = 0;
	failures += expect_errno("output lease cycle limit",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_OUTPUT_LEASE,
				       &lease_config),
				 EINVAL);
	lease_config.cycle_budget = 3;
	lease_config.timeout_ms = ELC_OUTPUT_LEASE_TIMEOUT_MS_MAX + 1U;
	errno = 0;
	failures += expect_errno("output lease timeout limit",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_OUTPUT_LEASE,
				       &lease_config),
				 EINVAL);
	lease_config.timeout_ms = 0;
	lease_config.config_generation++;
	errno = 0;
	failures += expect_errno("stale output lease configuration",
				 ioctl(fd,
				       ELC_IOC_CONFIGURE_OUTPUT_LEASE,
				       &lease_config),
				 ESTALE);
	lease_config.config_generation = io_status.config_generation;
	if (ioctl(fd, ELC_IOC_CONFIGURE_OUTPUT_LEASE,
		  &lease_config) < 0) {
		fprintf(stderr, "FAIL: configure inactive output lease: %s\n",
			strerror(errno));
		failures++;
	} else {
		printf("PASS: configured three-cycle output lease\n");
	}
	lease_status.config_generation = io_status.config_generation;
	lease_status.timeout_ms = 1;
	errno = 0;
	failures += expect_errno("output lease status reserved timeout",
				 ioctl(fd,
				       ELC_IOC_GET_OUTPUT_LEASE_STATUS,
				       &lease_status),
				 EINVAL);
	lease_status.timeout_ms = 0;
	if (ioctl(fd, ELC_IOC_GET_OUTPUT_LEASE_STATUS,
		  &lease_status) < 0) {
		fprintf(stderr, "FAIL: inactive output lease status: %s\n",
			strerror(errno));
		failures++;
	} else if (!lease_status.enabled || lease_status.valid ||
		   lease_status.configured_cycles != 3 ||
		   lease_status.remaining_cycles != 3 ||
		   lease_status.renewal_count || lease_status.expiry_count) {
		fprintf(stderr,
			"FAIL: inactive output lease status is inconsistent "
			"(enabled=%u valid=%u cfg=%u rem=%u)\n",
			lease_status.enabled, lease_status.valid,
			lease_status.configured_cycles,
			lease_status.remaining_cycles);
		failures++;
	} else {
		printf("PASS: inactive output lease is enabled, seeded, invalid while inactive\n");
	}
	lease_renew.config_generation = io_status.config_generation;
	errno = 0;
	failures += expect_errno("output lease renewal while inactive",
				 ioctl(fd,
				       ELC_IOC_RENEW_OUTPUT_LEASE,
				       &lease_renew),
				 EINVAL);
	slave_status.reserved0[0] = 1;
	errno = 0;
	failures += expect_errno("configured-slave status reserved field",
				 ioctl(fd,
				       ELC_IOC_GET_CONFIG_SLAVE_STATUS,
				       &slave_status),
				 EINVAL);
	slave_status.reserved0[0] = 0;
	slave_status.config_generation = io_status.config_generation + 1;
	errno = 0;
	failures += expect_errno("stale configured-slave status generation",
				 ioctl(fd,
				       ELC_IOC_GET_CONFIG_SLAVE_STATUS,
				       &slave_status),
				 ESTALE);
	slave_status.config_generation = io_status.config_generation;
	slave_status.config_id = 99;
	errno = 0;
	failures += expect_errno("unknown configured-slave status ID",
				 ioctl(fd,
				       ELC_IOC_GET_CONFIG_SLAVE_STATUS,
				       &slave_status),
				 ENOENT);
	domain_status.reserved0[0] = 1;
	errno = 0;
	failures += expect_errno("domain status reserved field",
				 ioctl(fd, ELC_IOC_GET_DOMAIN_STATUS,
				       &domain_status),
				 EINVAL);
	domain_status.reserved0[0] = 0;
	domain_status.config_generation = io_status.config_generation + 1;
	errno = 0;
	failures += expect_errno("stale domain status generation",
				 ioctl(fd, ELC_IOC_GET_DOMAIN_STATUS,
				       &domain_status),
				 ESTALE);
	domain_status.config_generation = io_status.config_generation;
	domain_status.domain_config_id = 99;
	errno = 0;
	failures += expect_errno("unknown domain status ID",
				 ioctl(fd, ELC_IOC_GET_DOMAIN_STATUS,
				       &domain_status),
				 ENOENT);
	domain_status.domain_config_id = UINT32_MAX;
	if (ioctl(fd, ELC_IOC_GET_DOMAIN_STATUS, &domain_status) < 0) {
		fprintf(stderr, "FAIL: implicit domain inactive status: %s\n",
			strerror(errno));
		failures++;
	} else if (domain_status.active || domain_status.data_valid ||
		   domain_status.domain_size != 3) {
		fprintf(stderr, "FAIL: implicit domain inactive status invalid\n");
		failures++;
	} else {
		printf("PASS: implicit domain inactive status is clean\n");
	}
	slave_status.config_id = 1;
	if (ioctl(fd, ELC_IOC_GET_CONFIG_SLAVE_STATUS,
		  &slave_status) < 0) {
		fprintf(stderr,
			"FAIL: configured-slave inactive status failed: %s\n",
			strerror(errno));
		failures++;
	} else if (slave_status.active || slave_status.online ||
		   slave_status.operational || slave_status.data_valid ||
		   slave_status.state_result != -ENODATA) {
		fprintf(stderr,
			"FAIL: configured-slave inactive status is not clean\n");
		failures++;
	} else {
		printf("PASS: configured-slave inactive status is invalid\n");
	}
	snapshot.flags = 1;
	errno = 0;
	failures += expect_errno("unsupported input snapshot flags",
				 ioctl(fd, ELC_IOC_GET_INPUT_SNAPSHOT,
				       &snapshot),
				 EINVAL);
	snapshot.flags = 0;
	errno = 0;
	failures += expect_errno("input snapshot while inactive",
				 ioctl(fd, ELC_IOC_GET_INPUT_SNAPSHOT,
				       &snapshot),
				 EINVAL);
	output.flags = 1;
	errno = 0;
	failures += expect_errno("unsupported output publish flags",
				 ioctl(fd, ELC_IOC_PUBLISH_OUTPUT, &output),
				 EINVAL);
	output.flags = 0;
	output.domain_config_id = 1;
	errno = 0;
	failures += expect_errno("output publish reserved field",
				 ioctl(fd, ELC_IOC_PUBLISH_OUTPUT, &output),
				 EINVAL);
	output.domain_config_id = 0;
	errno = 0;
	failures += expect_errno("output publish while inactive",
				 ioctl(fd, ELC_IOC_PUBLISH_OUTPUT, &output),
				 EINVAL);
	arm.flags = 1;
	errno = 0;
	failures += expect_errno("unsupported output arm flags",
				 ioctl(fd, ELC_IOC_ARM_OUTPUTS, &arm),
				 EINVAL);
	arm.flags = 0;
	errno = 0;
	failures += expect_errno("output arm while inactive",
				 ioctl(fd, ELC_IOC_ARM_OUTPUTS, &arm),
				 EINVAL);
	disarm.flags = 1;
	errno = 0;
	failures += expect_errno("unsupported output disarm flags",
				 ioctl(fd, ELC_IOC_DISARM_OUTPUTS, &disarm),
				 EINVAL);
	disarm.flags = 0;
	errno = 0;
	failures += expect_errno("output disarm while inactive",
				 ioctl(fd, ELC_IOC_DISARM_OUTPUTS, &disarm),
				 EINVAL);
	cycle_activate.cycle_period_ns = ELC_CYCLE_PERIOD_MIN_NS - 1;
	errno = 0;
	failures += expect_errno("cycle period below minimum",
				 ioctl(fd, ELC_IOC_CYCLE_ACTIVATE,
				       &cycle_activate),
				 EINVAL);
	cycle_activate.cycle_period_ns = ELC_CYCLE_PERIOD_MAX_NS + 1U;
	errno = 0;
	failures += expect_errno("cycle period above maximum",
				 ioctl(fd, ELC_IOC_CYCLE_ACTIVATE,
				       &cycle_activate),
				 EINVAL);
	cycle_activate.cycle_period_ns = 1000000;
	cycle_activate.flags = 1;
	errno = 0;
	failures += expect_errno("unsupported cycle flags",
				 ioctl(fd, ELC_IOC_CYCLE_ACTIVATE,
				       &cycle_activate),
				 EINVAL);

	if (close(fd) < 0) {
		fprintf(stderr, "FAIL: close: %s\n", strerror(errno));
		failures++;
	}

	if (failures) {
		fprintf(stderr, "elc_abi_test: %d failure(s)\n", failures);
		return 1;
	}

	return 0;
}
