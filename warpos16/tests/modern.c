#include <stdarg.h>
#include <stddef.h>
#include "probe.h"

#if !defined(__WARPOS__) || __GNUC__ != 16 || __GNUC_MINOR__ != 2
#error Build this translation unit with the GCC 16.2 WarpOS target
#endif

_Static_assert(offsetof(struct Packet, right) == 6, "Amiga pointer layout");
_Static_assert(offsetof(struct FloatField, payload) == 8, "double alignment");

volatile int modern_hits;

int modern_invoke(IntegerCallback callback, const struct Packet *packet)
{
    int value = callback(packet, 1, 2, 3, 4, 5, 6, 7, 101);
    return storm_hits == 1 ? value : -1;
}

double modern_callback(const struct Packet *packet, double value, int factor)
{
    if (packet->tag != 604 || *packet->right != 29 || factor != 7)
        return -1.0;
    ++modern_hits;
    return *packet->left + value * factor;
}

FloatCallback modern_get_callback(void)
{
    return modern_callback;
}

int modern_send(void)
{
    return storm_read(16, -19.625, 0x1357);
}

struct Result modern_read(int tag, ...)
{
    va_list args;
    va_start(args, tag);
    int first = va_arg(args, int);
    double near = va_arg(args, double);
    int a = va_arg(args, int);
    int b = va_arg(args, int);
    double split = va_arg(args, double);
    int tail = va_arg(args, int);
    va_end(args);

    if (tag != 295 || first != 17 || near != 6.25 || a != 3 || b != 5 ||
        split != -9.3 || tail != 0x2468)
        return (struct Result){ -1 };
    return (struct Result){ 604 };
}
