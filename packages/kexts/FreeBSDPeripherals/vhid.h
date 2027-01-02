// /dev/vhid, with which a program provides a HID device that it talks to itself, such as one connected through Bluetooth.
// Each open file is one device, which VHID_CREATE adds and closing removes. Writing sends one input report to the drivers.
// Reading takes one report from them: the type, HID_OUTPUT_REPORT or HID_FEATURE_REPORT, and then the report. As with USB,
// reports start with their number if the device numbers them.
#pragma once

#include <sys/ioccom.h>

#define VHID_MAX_DESCRIPTOR 4096
#define VHID_MAX_REPORT 1024

struct vhid_create {
	unsigned long long descriptor; // address of the report descriptor
	unsigned short size, vendor, product, version;
	char name[80], serial[80];
};
#define VHID_CREATE _IOW('V', 1, struct vhid_create)
