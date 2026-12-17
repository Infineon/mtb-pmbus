/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "mtb-pmbus", "index.html", [
    [ "PMBus Middleware Library", "index.html", "index" ],
    [ "API Reference", "topics.html", "topics" ],
    [ "Data Structures", "annotated.html", [
      [ "Data Structures", "annotated.html", "annotated_dup" ],
      [ "Data Fields", "functions.html", [
        [ "All", "functions.html", null ],
        [ "Variables", "functions_vars.html", null ]
      ] ]
    ] ],
    [ "Changelog", "group_pmbus_changelog.html", null ],
    [ "Target Mode: Security Configuration (PMBus 1.5)", "guide_target_mode_security_manual_configuration.html", [
      [ "How to use this guide", "guide_target_mode_security_manual_configuration.html#how-to-use-this-guide", null ],
      [ "Supported features", "guide_target_mode_security_manual_configuration.html#supported-features", [
        [ "Features that are not supported", "guide_target_mode_security_manual_configuration.html#features-that-are-not-supported", null ]
      ] ],
      [ "Sharing the work between the middleware and your application", "guide_target_mode_security_manual_configuration.html#sharing-the-work-between-the-middleware-and-your-application", null ],
      [ "Common configuration", "guide_target_mode_security_manual_configuration.html#common-configuration", [
        [ "Compile-time options", "guide_target_mode_security_manual_configuration.html#compile-time-options", null ],
        [ "Instance configuration", "guide_target_mode_security_manual_configuration.html#instance-configuration", null ],
        [ "Security per instance", "guide_target_mode_security_manual_configuration.html#security-per-instance", null ],
        [ "Reporting errors", "guide_target_mode_security_manual_configuration.html#reporting-errors", null ]
      ] ],
      [ "Security Level 0", "guide_target_mode_security_manual_configuration.html#security-level-0", [
        [ "What Level 0 provides", "guide_target_mode_security_manual_configuration.html#what-level-0-provides", null ],
        [ "Level 0 configuration checklist", "guide_target_mode_security_manual_configuration.html#level-0-configuration-checklist", null ],
        [ "Compile-time options and instance configuration", "guide_target_mode_security_manual_configuration.html#compile-time-options-and-instance-configuration", null ],
        [ "Commands, buffers and command table entries", "guide_target_mode_security_manual_configuration.html#commands-buffers-and-command-table-entries", null ],
        [ "Callbacks", "guide_target_mode_security_manual_configuration.html#callbacks", null ],
        [ "PASSKEY", "guide_target_mode_security_manual_configuration.html#passkey", null ],
        [ "ACCESS_CONTROL", "guide_target_mode_security_manual_configuration.html#access_control", null ],
        [ "WRITE_PROTECT", "guide_target_mode_security_manual_configuration.html#write_protect", null ],
        [ "Persistent data and start-up", "guide_target_mode_security_manual_configuration.html#persistent-data-and-start-up", null ],
        [ "Default access control", "guide_target_mode_security_manual_configuration.html#default-access-control", null ],
        [ "Reporting errors at Level 0", "guide_target_mode_security_manual_configuration.html#reporting-errors-at-level-0", null ],
        [ "Other PMBus 1.5 changes at Level 0", "guide_target_mode_security_manual_configuration.html#other-pmbus-15-changes-at-level-0", null ],
        [ "Migrating from 1.4.0", "guide_target_mode_security_manual_configuration.html#migrating-from-140", null ],
        [ "Complete Level 0 template", "guide_target_mode_security_manual_configuration.html#complete-level-0-template", null ],
        [ "Checking the configuration at Level 0", "guide_target_mode_security_manual_configuration.html#checking-the-configuration-at-level-0", null ],
        [ "Troubleshooting Level 0", "guide_target_mode_security_manual_configuration.html#troubleshooting-level-0", null ]
      ] ],
      [ "Security Level 1", "guide_target_mode_security_manual_configuration.html#security-level-1", [
        [ "What Level 1 provides", "guide_target_mode_security_manual_configuration.html#what-level-1-provides", null ],
        [ "Level 1 configuration checklist", "guide_target_mode_security_manual_configuration.html#level-1-configuration-checklist", null ],
        [ "Compile-time options and instance configuration", "guide_target_mode_security_manual_configuration.html#compile-time-options-and-instance-configuration-1", null ],
        [ "Commands, buffers and command table entries", "guide_target_mode_security_manual_configuration.html#commands-buffers-and-command-table-entries-1", null ],
        [ "Command callbacks", "guide_target_mode_security_manual_configuration.html#command-callbacks", null ],
        [ "Profile, version and capability registers", "guide_target_mode_security_manual_configuration.html#profile-version-and-capability-registers", null ],
        [ "Transferring data with SECURITY_AUTOINCREMENT", "guide_target_mode_security_manual_configuration.html#transferring-data-with-security_autoincrement", null ],
        [ "Providing the READ_NONCE command (optional)", "guide_target_mode_security_manual_configuration.html#providing-the-read_nonce-command-optional", null ],
        [ "Providing dynamic PASSKEYs (optional)", "guide_target_mode_security_manual_configuration.html#providing-dynamic-passkeys-optional", null ],
        [ "Security HAL", "guide_target_mode_security_manual_configuration.html#security-hal", null ],
        [ "Running Security Actions", "guide_target_mode_security_manual_configuration.html#running-security-actions", null ],
        [ "Attestation of the target (Security Action 0x00)", "guide_target_mode_security_manual_configuration.html#attestation-of-the-target-security-action-0x00", null ],
        [ "PSK0 provisioning (Security Action 0x05)", "guide_target_mode_security_manual_configuration.html#psk0-provisioning-security-action-0x05", null ],
        [ "Example host script for provisioning", "guide_target_mode_security_manual_configuration.html#example-host-script-for-provisioning", null ],
        [ "Start-up at Level 1", "guide_target_mode_security_manual_configuration.html#start-up-at-level-1", null ],
        [ "Other PMBus 1.5 changes at Level 1", "guide_target_mode_security_manual_configuration.html#other-pmbus-15-changes-at-level-1", null ],
        [ "Migrating to Level 1", "guide_target_mode_security_manual_configuration.html#migrating-to-level-1", null ],
        [ "Complete Level 1 template", "guide_target_mode_security_manual_configuration.html#complete-level-1-template", null ],
        [ "Checking the configuration at Level 1", "guide_target_mode_security_manual_configuration.html#checking-the-configuration-at-level-1", null ],
        [ "Troubleshooting Level 1", "guide_target_mode_security_manual_configuration.html#troubleshooting-level-1", null ]
      ] ]
    ] ],
    [ "Design Considerations: Setup and Initialization", "guide_design_considerations_setup_and_initialization.html", [
      [ "Solution Configuration", "guide_design_considerations_setup_and_initialization.html#solution-configuration", [
        [ "Migration steps from manual configuration", "guide_design_considerations_setup_and_initialization.html#migration-steps-from-manual-configuration-1", null ]
      ] ],
      [ "Initialization Sequence", "guide_design_considerations_setup_and_initialization.html#initialization-sequence", [
        [ "Target Mode", "guide_design_considerations_setup_and_initialization.html#target-mode", null ],
        [ "Controller Mode", "guide_design_considerations_setup_and_initialization.html#controller-mode", null ]
      ] ]
    ] ],
    [ "Design Considerations: Protocols and Features", "guide_design_considerations_protocols_and_features.html", [
      [ "Communication Protocols", "guide_design_considerations_protocols_and_features.html#communication-protocols", [
        [ "Target Mode", "guide_design_considerations_protocols_and_features.html#target-mode-1", null ],
        [ "Controller Mode", "guide_design_considerations_protocols_and_features.html#controller-mode-1", null ]
      ] ],
      [ "Timeout Handling", "guide_design_considerations_protocols_and_features.html#timeout-handling", null ],
      [ "Callback Handling", "guide_design_considerations_protocols_and_features.html#callback-handling", [
        [ "Target Mode", "guide_design_considerations_protocols_and_features.html#target-mode-2", [
          [ "Command Callback", "guide_design_considerations_protocols_and_features.html#command-callback", null ],
          [ "General Callback", "guide_design_considerations_protocols_and_features.html#general-callback", null ],
          [ "Error Event Classification", "guide_design_considerations_protocols_and_features.html#error-event-classification", null ]
        ] ],
        [ "Controller Mode", "guide_design_considerations_protocols_and_features.html#controller-mode-2", [
          [ "Event Callback", "guide_design_considerations_protocols_and_features.html#event-callback", null ]
        ] ]
      ] ],
      [ "Command Organization", "guide_design_considerations_protocols_and_features.html#command-organization", [
        [ "Command Capabilities", "guide_design_considerations_protocols_and_features.html#command-capabilities", null ],
        [ "Implemented Commands", "guide_design_considerations_protocols_and_features.html#implemented-commands", null ],
        [ "Extended Commands Support", "guide_design_considerations_protocols_and_features.html#extended-commands-support", null ],
        [ "Security Commands", "guide_design_considerations_protocols_and_features.html#security-commands", null ]
      ] ],
      [ "Data Format Conversion Functions", "guide_design_considerations_protocols_and_features.html#data-format-conversion-functions", null ],
      [ "Optional Signals", "guide_design_considerations_protocols_and_features.html#optional-signals", null ],
      [ "Logging", "guide_design_considerations_protocols_and_features.html#logging", null ],
      [ "Low Power Support", "guide_design_considerations_protocols_and_features.html#low-power-support", null ],
      [ "Compile Time Options", "guide_design_considerations_protocols_and_features.html#compile-time-options-1", null ]
    ] ],
    [ "Design Considerations: Hardware and Timeout", "guide_design_considerations_hardware_and_timeout.html", [
      [ "Host Notify Protocol", "guide_design_considerations_hardware_and_timeout.html#host-notify-protocol", [
        [ "Target Mode", "guide_design_considerations_hardware_and_timeout.html#target-mode-3", null ],
        [ "Controller Mode", "guide_design_considerations_hardware_and_timeout.html#controller-mode-3", null ]
      ] ],
      [ "Hardware-Dependent Layer", "guide_design_considerations_hardware_and_timeout.html#hardware-dependent-layer", [
        [ "Limitations and Exceptions of the Zone Feature (Target Mode)", "guide_design_considerations_hardware_and_timeout.html#limitations-and-exceptions-of-the-zone-feature-target-mode", null ],
        [ "Quick Command with Read Direction Limitation (Controller Mode)", "guide_design_considerations_hardware_and_timeout.html#quick-command-with-read-direction-limitation-controller-mode", null ],
        [ "SCB I2C Configuration", "guide_design_considerations_hardware_and_timeout.html#scb-i2c-configuration", [
          [ "Target Mode", "guide_design_considerations_hardware_and_timeout.html#target-mode-4", null ],
          [ "Controller Mode", "guide_design_considerations_hardware_and_timeout.html#controller-mode-4", null ]
        ] ],
        [ "Different Timeout Detection HW Implementations", "guide_design_considerations_hardware_and_timeout.html#different-timeout-detection-hw-implementations", null ],
        [ "Timeout Detection Configuration", "guide_design_considerations_hardware_and_timeout.html#timeout-detection-configuration", [
          [ "TGS Extended Bus Recovery", "guide_design_considerations_hardware_and_timeout.html#tgs-extended-bus-recovery", null ]
        ] ],
        [ "Frequency Selection for Timeout Handling", "guide_design_considerations_hardware_and_timeout.html#frequency-selection-for-timeout-handling", null ],
        [ "Hardware Configuration of the SMBALERT Signal", "guide_design_considerations_hardware_and_timeout.html#hardware-configuration-of-the-smbalert-signal", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"annotated.html",
"group__group__pmbus__macro__log.html#gaef57cb66678b33a800f7860975d72a82",
"group__group__pmbus__trgt__enums.html#gga426197c6d8c9f79a45b1acf2325238c8aeac77695ce7791720400a69447b86efa",
"pages.html"
];

var SYNCONMSG = 'click to disable panel synchronization';
var SYNCOFFMSG = 'click to enable panel synchronization';