#include <stdarg.h>
#include "probe.h"

extern int puts(const char *);
volatile int storm_hits;

int storm_callback(const struct Packet *packet, int a, int b, int c, int d,
                   int e, int f, int g, int stack_arg)
{
    if (packet->tag != 604 || *packet->left != 13 || *packet->right != 29)
        return -1;
    if (a != 1 || b != 2 || c != 3 || d != 4 || e != 5 || f != 6 || g != 7)
        return -2;
    ++storm_hits;
    return stack_arg + *packet->right;
}

int storm_read(int tag, ...)
{
    va_list args;
    double value;
    int tail;
    va_start(args, tag);
    value = va_arg(args, double);
    tail = va_arg(args, int);
    va_end(args);
    return tag == 16 && value == -19.625 && tail == 0x1357;
}

static int fail(const char *text)
{
    puts(text);
    return 20;
}

int main(void)
{
    int left = 13, right = 29;
    struct Packet packet;
    struct Result reply;
    FloatCallback callback;
    double value;
    packet.left = &left;
    packet.tag = 604;
    packet.right = &right;

    if (modern_invoke(storm_callback, &packet) != 130 || storm_hits != 1)
        return fail("FAIL GCC 16 -> Storm callback");
    puts("PASS GCC 16 -> Storm callback + stack argument");

    callback = modern_get_callback();
    value = callback(&packet, 3.125, 7);
    if (value != 34.875 || modern_hits != 1)
        return fail("FAIL Storm -> GCC 16 callback");
    puts("PASS Storm -> GCC 16 callback + double return");

    if (!modern_send())
        return fail("FAIL GCC 16 -> Storm varargs");
    puts("PASS GCC 16 -> Storm varargs -19.625");

    /* With the hidden result pointer in r3, -9.3 spans r10 and 56(r1).
       Its low word is nonzero, so missing the stack half fails the test. */
    reply = modern_read(295, 17, 6.25, 3, 5, -9.3, 0x2468);
    if (reply.value != 604)
        return fail("FAIL Storm -> GCC 16 varargs");
    puts("PASS Storm -> GCC 16 varargs 6.25 / -9.3 + struct return");

    if (storm_hits != 1 || modern_hits != 1)
        return fail("FAIL shared data");
    puts("PASS WarpOS mixed ABI");
    return 0;
}
