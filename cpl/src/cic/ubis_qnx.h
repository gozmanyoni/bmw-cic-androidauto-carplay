#include <stdint.h>
/* QNX 6, SH4 ILP32. Unused callback slot kept as a 32-bit field. */
struct asinfo_entry {
    uint64_t start, end;
    uint16_t owner, name, attr, priority;
    uint32_t callback_slot, spare;
};
struct strings_entry {char data[4];};
_Static_assert(sizeof(struct asinfo_entry)==32, "unexpected asinfo layout");
extern int64_t lseek64(int, int64_t, int);
