/* Keep particle allocation separate to fit two existing wrapper padding gaps. */
#include <stdint.h>
#ifdef HEARTGOLD_PARTICLE_READ_TEST
extern void *ParticleTest_Allocate(uint32_t, uint32_t, int, const char *, uint32_t);
#define ALLOCATE ParticleTest_Allocate
#define LABEL "arc_tool.c"
#else
#define ALLOCATE ((void *(*)(uint32_t, uint32_t, int, const char *, uint32_t))0x02210A75)
#define LABEL ((const char *)0x0223C1CC)
#endif

void *HeartGold_ParticleAllocate(uint32_t heap, uint32_t size)
{
    void *data = ALLOCATE(heap, size, 0, LABEL, 187);
    // Resource buffers are freed before next turn's AI; GFL's owner metadata
    // makes native particle cleanup free the actual heap automatically.
    if (!data && heap == 0x8013)
        data = ALLOCATE(0x8012, size, 0, LABEL, 187);
    return data;
}
