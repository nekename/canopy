// Types what keyboards send on the text console, in the place of FreeBSD's vt(4).
#include <sys/param.h>
#include <sys/kbio.h>
#include <dev/kbd/kbdreg.h>
#include "nodes.h"

static const char *const keys[] = {
	[F(1)] = "\033OP", [F(2)] = "\033OQ", [F(3)] = "\033OR", [F(4)] = "\033OS", [F(5)] = "\033[15~",
	[F(6)] = "\033[17~", [F(7)] = "\033[18~", [F(8)] = "\033[19~", [F(9)] = "\033[20~", [F(10)] = "\033[21~",
	[F(11)] = "\033[23~", [F(12)] = "\033[24~", [F(49)] = "\033[H", [F(50)] = "\033[A", [F(51)] = "\033[5~",
	[F(53)] = "\033[D", [F(55)] = "\033[C", [F(57)] = "\033[F", [F(58)] = "\033[B", [F(59)] = "\033[6~",
	[F(60)] = "\033[2~", [F(61)] = "\033[3~",
};

static void
type(u_int c)
{
	const char *string = NULL;

	if (c == (SPCLKEY | BKEY | BTAB))
		string = "\033[Z";
	else if ((c & (SPCLKEY | FKEY)) == (SPCLKEY | FKEY) && KEYCHAR(c) < nitems(keys))
		string = keys[KEYCHAR(c)];
	else if ((KEYFLAGS(c) & ~MKEY) == 0) {
		if (c & MKEY)
			node_type('\033');
		// Characters are Unicode, and the terminal takes UTF-8.
		c = KEYCHAR(c);
		if (c >= 0x80) {
			node_type(0xc0 | c >> 6);
			c = 0x80 | (c & 0x3f);
		}
		node_type(c);
	}
	while (string != NULL && *string != '\0')
		node_type(*string++);
}

static int
console_event(keyboard_t *kbd, int event, void *arg)
{
	u_int c;

	if (event == KBDIO_UNLOADING)
		return (kbd_release(kbd, console_event));
	// A program that reads input devices, such as a display server, has the keyboard to itself.
	while ((c = kbdd_read_char(kbd, false)) != NOKEY) {
		if (c != ERRKEY && (c & RELKEY) == 0 && !nodes_open())
			type(c);
	}
	return (0);
}

// Drivers call these to add device nodes for keyboards, which only FreeBSD's vt(4) and Xorg use.
int
kbd_attach(keyboard_t *kbd)
{
	mtx_lock(&Giant);
	if (kbd_allocate(kbd->kb_name, kbd->kb_unit, console_event, console_event, NULL) >= 0)
		kbdd_enable(kbd);
	mtx_unlock(&Giant);
	return (0);
}

int
kbd_detach(keyboard_t *kbd)
{
	return (0);
}

static void
console_init(void *unused)
{
	kbdinit();
}
SYSINIT(console, SI_SUB_DRIVERS, SI_ORDER_FIRST, console_init, NULL);
