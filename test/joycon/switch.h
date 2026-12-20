// SPDX-License-Identifier: GPL-2.0-only
// Type names needed by the shared Bluetooth utility declarations.
#pragma once
#include "stratosphere.hpp"
struct BtdrvAddress{u8 address[6];};
struct BtdrvClassOfDevice{u8 data[3];}; using BtdrvBluetoothPinCode=int;
using BtdrvAdapterProperty=int; struct BtdrvHidReport{u16 size;u8 data[512];}; using BtdrvBluetoothHhReportType=int;
using SetSysBluetoothDevicesSettings=int; using BtdrvEventType=int; using BtdrvEventInfo=int;
using BtdrvHidEventType=int; using BtdrvHidEventInfo=int; using BtdrvBleEventType=int;
using BtdrvBleEventInfo=int; using BtdrvHidReportEventInfo=int;
