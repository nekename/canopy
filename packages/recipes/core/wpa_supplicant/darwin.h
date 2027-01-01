// What wpa_supplicant takes from FreeBSD's headers
#pragma once

#define SOCK_CLOEXEC 0
#define SOCK_NONBLOCK 0
#define __packed __attribute__((packed))
#define __aligned(x) __attribute__((aligned(x)))

// The driver for BSD calls it by net80211's name.
#define WPA_CIPHER_BIP_CMAC_128 WPA_CIPHER_AES_128_CMAC
