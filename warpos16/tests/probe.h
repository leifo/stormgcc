#ifndef WARPOS_PROBE_H
#define WARPOS_PROBE_H

/* These declarations cross the compiler boundary in both directions. */
struct Packet {
    const int *left;
    unsigned short tag;
    const int *right;
};

struct FloatField {
    short tag;
    double payload;
};

struct Result {
    int value;
};

typedef char check_packet[sizeof(struct Packet) == 10 ? 1 : -1];
typedef char check_double[sizeof(struct FloatField) == 16 ? 1 : -1];
typedef char check_word[sizeof(int) == 4 && sizeof(void *) == 4 ? 1 : -1];

typedef int (*IntegerCallback)(const struct Packet *, int, int, int, int,
                               int, int, int, int);
typedef double (*FloatCallback)(const struct Packet *, double, int);

extern volatile int storm_hits;
extern volatile int modern_hits;
int modern_invoke(IntegerCallback callback, const struct Packet *packet);
FloatCallback modern_get_callback(void);
struct Result modern_read(int tag, ...);
int storm_read(int tag, ...);
int modern_send(void);

#endif
