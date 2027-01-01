typedef char storm_int_size[sizeof(int) == 4 ? 1 : -1];
typedef char storm_pointer_size[sizeof(void *) == 4 ? 1 : -1];
struct message { void *p; short n; void *q; };
typedef char storm_field_alignment[sizeof(struct message) == 10 ? 1 : -1];
unsigned storm_probe(const unsigned char *s, unsigned n)
{
    unsigned sum = 0;
    while (n--)
        sum += *s++;
    return sum;
}
double storm_probe_double(void) { return 6.25; }
double storm_probe_one(void) { return 1.0; }
