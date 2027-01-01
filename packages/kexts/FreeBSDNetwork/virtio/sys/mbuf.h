// FreeBSDPeripherals has a stand-in for this header, as it has no packets.
#pragma once
#include <compat/sys/mbuf.h>

// The layer has no packets made of unmapped pages. FreeBSD's scatter lists support them.
#define M_EXTPG 0
#define M_ASSERTEXTPG(m)
#define m_epg_pagelen(m, page, offset) PAGE_SIZE
#define m_epg_hdrlen m_len
#define m_epg_trllen m_len
#define m_epg_1st_off m_len
#define m_epg_npgs m_len
#define m_epg_last_len m_len
#define m_epg_hdr m_data
#define m_epg_trail m_data
#define m_epg_pa m_data
