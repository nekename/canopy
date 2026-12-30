/* What libSystem calls when a process starts or forks, and that needs no work here:
 * - corecrypto's generator checks the process ID instead;
 * - PureDarwin's libxpc connects when it is first used, and a child may not use its parent's connections. */
void _libxpc_initializer(void) {}
void xpc_atfork_prepare(void) {}
void xpc_atfork_parent(void) {}
void xpc_atfork_child(void) {}
void cc_atfork_prepare(void) {}
void cc_atfork_parent(void) {}
void cc_atfork_child(void) {}
void _libtrace_fork_child(void) {}
void _sanitizers_init(const char *envp[], const char *apple[]) {}
