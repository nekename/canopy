// Scatter lists support network buffers too. Only network adapters have any.
#pragma once
#ifdef NETWORK
#include_next <sys/mbuf.h>
#else
#include <sys/param.h>

struct mbuf {
	struct mbuf *m_next;
	caddr_t m_data;
	int m_len, m_flags;
	int m_epg_hdrlen, m_epg_trllen, m_epg_1st_off, m_epg_npgs, m_epg_last_len;
	char *m_epg_hdr, *m_epg_trail;
	vm_paddr_t *m_epg_pa;
};

#define mtod(m, type) ((type)(m)->m_data)
#define M_EXTPG 1
#define M_ASSERTEXTPG(m)
#define m_epg_pagelen(m, page, offset) PAGE_SIZE
#endif
