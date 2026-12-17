# PMBus Middleware Library 1.5.0 Release Notes

For a complete description of the PMBus Middleware, refer to the [README.md](./README.md) and the [PMBus Reference Manual](https://infineon.github.io/mtb-pmbus/html/index.html)

## Important: PMBus Configurator and personality support

The PMBus Configurator and the PMBus personalities (the Solution Personality in the Device Configurator) **do not support the PMBus 1.5 features of this release**. Create the configuration for the PMBus specification 1.5 manually. Support from the PMBus Configurator will be provided in the next release (1.6.0).

- To configure the PMBus 1.5 features, including Security Level 0 and Security Level 1, follow the [Target Mode: Security Configuration (PMBus 1.5)](guides/target_mode_security_manual_configuration.md) guide.
- The security options and the Revision 1.5 choice that the personalities contain are not supported in this release.
- Existing designs are not affected. Regenerating the code of a 1.4.0 design with the personalities of this release produces the same code as before, except that the generated configuration structure sets the new member `errors_callback_ext` to `NULL`. The error callback of the design keeps working unchanged.

## What's Included?

New in this release:
 - PMBus 1.5 Secure Device Application Profile, Security Level 1 (enabled with `MTB_PMBUS_SUPPORT_SECURITY` and `MTB_PMBUS_SEC_LEVEL` set to 1):
   - The Security Memory Map with the SECURITY_BYTE (0x70), SECURITY_BLOCK (0x71) and SECURITY_AUTOINCREMENT (0x72) commands, and the READ_NONCE (0x0D) command.
   - Security Actions with attestation and PSK0 provisioning, supported by the application-provided Security HAL (`mtb_pmbus_sec_hal_t`).
   - Dynamic PASSKEY (`MTB_PMBUS_SUPPORT_DYN_PASSKEY`).
   - New compile time options `MTB_PMBUS_BLOCK_WRITE_SIZE_MIN`/`MAX`, `MTB_PMBUS_BLOCK_READ_SIZE_MIN`/`MAX`, `MTB_PMBUS_NONCE_SIZE` and `MTB_PMBUS_DYN_PASSKEY_SIZE`.
 - New APIs at Security Level 0 (with `MTB_PMBUS_SUPPORT_SECURITY` enabled): `mtb_pmbus_acl_read_isr`, which builds the read response of ACCESS_CONTROL in its `MTB_PMBUS_CMD_READ_REQ` event, and `mtb_pmbus_set_write_protect`, `mtb_pmbus_sec_apply_default_acl` and `mtb_pmbus_passkey_restore_state`, each with its `_isr` variant. An existing Security Level 0 application needs `mtb_pmbus_acl_read_isr`.
 - New APIs at Security Level 1: `mtb_pmbus_sec_set_fw_version`, the Security Memory Map functions `mtb_pmbus_sec_mem_*`, `mtb_pmbus_sec_block_*` and `mtb_pmbus_sec_autoinc_*`, the nonce functions `mtb_pmbus_get_nonce_isr` and `mtb_pmbus_nonce_consume_isr`, the Security Action functions `mtb_pmbus_sec_act_*` and `mtb_pmbus_sec_attest_*`, the checks `mtb_pmbus_sec_check_l1_cmds` and `mtb_pmbus_sec_hal_check`, and `mtb_pmbus_passkey_dyn_process` for the dynamic PASSKEY.
 - The error events are 64-bit values. When set, the new optional callback `errors_callback_ext` is called instead of `errors_callback` and receives all of them, including the new `MTB_PMBUS_ERR_INVALID_DATA`. Without it, `errors_callback` keeps its signature and receives the events 0-31; `MTB_PMBUS_ERR_INVALID_DATA` is reported to it as `MTB_PMBUS_ERR_APP_NACK_BYTE`.
 - The TGS PMBus personality has the option Enable Extended Bus Recovery (disabled by default).
 - The new guide [Target Mode: Security Configuration (PMBus 1.5)](guides/target_mode_security_manual_configuration.md) and the "Error Event Classification" section of the guide [Design Considerations: Protocols and Features](guides/design_considerations_protocols_and_features.md).

To view the full list of changes, refer to [Changelog section](https://infineon.github.io/mtb-pmbus/html/group_pmbus_changelog.html).

## Supported Software and Tools

The middleware is verified with ModusToolbox 3.9 and the following toolchains:

| Toolchain | Version |
|---|---|
| GNU Arm Embedded Compiler (`GCC_ARM`) | 14.2.1 |
| Arm Compiler (`ARM`) | 6.22 |
| IAR C/C++ Compiler (`IAR`) | 9.70.4 |

## Security Level 1 and the Secure Device Application Profile

Security Level 1 of this middleware is stricter than Level 1 of the Secure Device Application Profile Rev 1.1 (Table 4-1). The Profile requires PASSKEY and SECURITY_BYTE at Level 1. The middleware requires PASSKEY, ACCESS_CONTROL, WRITE_PROTECT, SECURITY_BYTE, SECURITY_BLOCK and SECURITY_AUTOINCREMENT, and a block length of 8 within the configured block size ranges. A device that follows the requirements of the middleware also meets the command requirements of the Profile.

Not supported in this release: Security Level 2 and above (`MTB_PMBUS_SEC_LEVEL` greater than 1 stops the compilation) and the firmware update through the Security Action 01h.

## Defect Fixes

 - A one-byte read no longer reports a false `MTB_PMBUS_ERR_RD_TOO_MANY_BYTES` and no longer loses the `READ_DONE` and `DONE` events.

To view the full list of changes, refer to [Changelog section](https://infineon.github.io/mtb-pmbus/html/group_pmbus_changelog.html).

## Changes in Behavior and Compatibility

The items marked "security build" apply when `MTB_PMBUS_SUPPORT_SECURITY` is enabled. The published values, names and function signatures are unchanged; the structure changes are listed below. For the steps to migrate an existing Security Level 0 application, see [Migrating from 1.4.0](guides/target_mode_security_manual_configuration.md#migrating-from-140).

 - Security build: WRITE_PROTECT protects the PASSKEY and ACCESS_CONTROL commands like every other command (PMBus Part II Table 6). A write to them while protected is reported as `MTB_PMBUS_ERR_WR_TO_PROT_CMD`. This includes a PASSKEY write without data, which was reported as `MTB_PMBUS_ERR_WR_LESS_BYTES`.
 - Security build: a WRITE_PROTECT value that Part II Table 6 does not define (for example 01h to 03h) is NACKed, as invalid data (Part II 10.9.3). It is reported as `MTB_PMBUS_ERR_INVALID_DATA` to `errors_callback_ext` and as `MTB_PMBUS_ERR_APP_NACK_BYTE` to a legacy `errors_callback`. 1.4.0 accepted any value and treated a value that Table 6 does not list like 80h. `mtb_pmbus_set_write_protect` returns `MTB_PMBUS_STATUS_BAD_PARAM` for such a value.
 - Security build: an ACCESS_CONTROL write for a command that the target does not support is rejected and reported as `MTB_PMBUS_ERR_ACL_WR_REJECTED`.
 - Security build: a Process Call command that is protected by WRITE_PROTECT or by its Access Control Byte acknowledges the write phase. The read phase succeeds. A write is discarded and reported as `MTB_PMBUS_ERR_WR_TO_PROT_CMD`. 1.4.0 NACKed the first data byte.
 - Security build: PASSKEY block counts from 2 to the larger of 8 and the PASSKEY `data_size` are acknowledged in every state. In the states Locked and LockedOut a truncated write no longer reports `MTB_PMBUS_ERR_WR_LESS_BYTES`, and a `false` result of the application callback no longer NACKs a byte. A longer count in the state Locked is NACKed, counts as a failed attempt and is reported as `MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG`. A count of 2 or more in the state LockedOut is acknowledged and discarded.
 - Security build: `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` must be in the range 1 to 15. Set `enable_security` to `true` on every instance that follows the security requirements. The default `false` skips the checks of the mandatory security commands.
 - Security build: set the new member `passkey_match_cb`. Without it the middleware cannot NACK an invalid PASSKEY value in the state SetNotLocked, and a prefix of the stored passkey is accepted.
 - Security build: in the WRITE_PROTECT callback use `mtb_pmbus_set_write_protect_isr`, which validates the value and returns a status. `mtb_pmbus_apply_write_protect` keeps its previous behavior for values that do not come from the bus. Set `errors_callback_ext` to receive `MTB_PMBUS_ERR_INVALID_DATA`.
 - Security build: if the product needs the default access control of the Secure Device Application Profile, call the new `mtb_pmbus_sec_apply_default_acl` after restoring the access control bytes.
 - The instance structure `mtb_pmbus_stc_t` has changed. Rebuild the application with all files of this release and do not mix files of different versions.
 - `mtb_pmbus_stc_config_t` has the new member `errors_callback_ext` at the end. With `MTB_PMBUS_SUPPORT_SECURITY` enabled, the members `enable_security`, `passkey_match_cb` and, at Security Level 1, `sec_hal` are inserted before `revision`. Initialize the structure by member name.

## Known Issues and Limitations

No known issues.

## More information

For more information, refer to the following documents:

* [PMBus README.md](./README.md)
* [PMBus Reference Manual](https://infineon.github.io/mtb-pmbus/html/index.html)
* [ModusToolbox Software Environment, Quick Start Guide, Documentation, and Videos](https://www.infineon.com/cms/en/design-support/tools/sdk/modustoolbox-software/)
* [ModusToolbox Device Configurator Tool Guide](https://www.infineon.com/assets/row/public/documents/30/44/infineon-infineon-device-configurator-user-guide-usermanual-en.pdf?fileId=8ac78c8c92416ca5019277a000152389)
* [Infineon](http://www.infineon.com)

---
© 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG.  All rights reserved.
