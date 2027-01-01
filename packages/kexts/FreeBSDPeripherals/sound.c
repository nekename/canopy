// What FreeBSD's sound drivers need beyond the other drivers.
#include <dev/sound/pcm/sound.h>

kobj_t
kobj_create(kobj_class_t class, struct malloc_type *type, int flags)
{
	struct kobj *object = malloc(class->size, type, flags | M_ZERO);

	if (object != NULL)
		object->class = class;
	return ((kobj_t)object);
}

void
kobj_delete(kobj_t object, struct malloc_type *type)
{
	free(object, type);
}

kobjop_t
object_method(void *object, kobjop_desc_t desc)
{
	for (kobj_method_t *method = ((struct kobj *)object)->class->methods; method->desc != NULL; method++) {
		if (method->desc == desc)
			return (method->func);
	}
	return (desc->deflt.func);
}

// /dev/sndstat is the only way to find out what a device belongs to, and says so only then.
static void
sound_verbose(void *unused)
{
	snd_verbose = 1;
}
SYSINIT(sound_verbose, SI_SUB_DRIVERS, SI_ORDER_ANY, sound_verbose, NULL);

char *
sound_strndup(const char *string, size_t length)
{
	char *copy = malloc(length + 1, M_DEVBUF, M_WAITOK);

	strlcpy(copy, string, length + 1);
	return (copy);
}

int
sound_vasprintf(char **string, const char *format, va_list args)
{
	va_list copy;
	int length;

	va_copy(copy, args);
	length = vsnprintf(NULL, 0, format, copy);
	va_end(copy);
	*string = malloc(length + 1, M_DEVBUF, M_WAITOK);
	return (vsnprintf(*string, length + 1, format, args));
}
