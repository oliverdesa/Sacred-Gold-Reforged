/* The donor's SHA1 update/final imports are placeholders, leaving its seed unset. */
#include <stdint.h>

#ifdef HEARTGOLD_RNG_TEST
extern uint32_t HG_LCRandom(void);
#else
#define HG_LCRandom ((uint32_t (*)(void))0x0201FD45)
#endif

void HeartGold_SeedBattleRandom(uint32_t *context)
{
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t high = HG_LCRandom();
        context[i] = (high << 16) | HG_LCRandom();
    }
    context[2] = 0x6C078965;
    context[3] = 0x5D588B65;
    context[4] = 0x00269EC3;
    context[5] = 0;
}
