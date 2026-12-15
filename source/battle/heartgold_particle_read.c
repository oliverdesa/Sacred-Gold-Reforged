/* Particle commands already handle NULL; never read a resource into address zero. */
#include <stdint.h>
#ifdef HEARTGOLD_PARTICLE_READ_TEST
extern uint32_t ParticleTest_Length(uint32_t, uint32_t);
extern void *HeartGold_ParticleAllocate(uint32_t, uint32_t);
extern void ParticleTest_Read(void *, uint32_t, uint32_t);
#define LENGTH ParticleTest_Length
#define ALLOCATE HeartGold_ParticleAllocate
#define READ ParticleTest_Read
#else
#define LENGTH ((uint32_t (*)(uint32_t, uint32_t))0x022062DD)
#define ALLOCATE ((void *(*)(uint32_t, uint32_t))0x021E5CBD)
#define READ ((void (*)(void *, uint32_t, uint32_t))0x02206201)
#endif

void *HeartGold_ParticleRead(uint32_t archive, uint32_t file, uint32_t heap)
{
    heap &= 0xFFFF;
    uint32_t size = LENGTH(archive, file);
    void *data = ALLOCATE(heap, size);
    if (data)
        READ(data, archive, file);
    return data;
}
