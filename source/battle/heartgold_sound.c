/* Battle-owned Gen V sound heap. HeartGold's music archive stays native. */
#include <stdint.h>

typedef struct { void *buffer; void *heap; } BattleSound;
#ifdef HEARTGOLD_SOUND_TEST
extern BattleSound sound_state;
extern uint32_t GFL_FreeSize(uint32_t);
extern void *GFL_Allocate(uint32_t, uint32_t, int, const char *, uint16_t);
extern void GFL_Free(void *);
extern void GFL_Delete(uint32_t);
extern void *Snd_Create(void *, uint32_t);
extern void Snd_Destroy(void *);
extern void Snd_Load(void *, int);
extern void *Native_Sound(void);
#define STATE (&sound_state)
#else
#define STATE ((BattleSound *)0x021E67E0)
#define GFL_FreeSize ((uint32_t (*)(uint32_t))0x02211311)
#define GFL_Allocate ((void *(*)(uint32_t, uint32_t, int, const char *, uint16_t))0x02210A75)
#define GFL_Free ((void (*)(void *))0x02210AC5)
#define GFL_Delete ((void (*)(uint32_t))0x02210A49)
#define Snd_Create ((void *(*)(void *, uint32_t))0x020C9A0C)
#define Snd_Destroy ((void (*)(void *))0x020C9A7C)
#define Snd_Load ((void (*)(void *, int))0x020C9C04)
#define Native_Sound ((void *(*)(void))0x020043F9)
#endif

void *HeartGold_BattleSoundHeap(void)
{
    BattleSound *state = STATE;
    /* Keep 48 KiB available for later effects; allocation failure retains
       the donor's native sound fallback instead of aborting a battle. */
    if (!state->heap && GFL_FreeSize(19) >= 0x24040) {
        state->buffer = GFL_Allocate(19, 0x18000, 0, 0, 0);
        if (state->buffer) {
            state->heap = Snd_Create(state->buffer, 0x18000);
            if (!state->heap) {
                GFL_Free(state->buffer);
                state->buffer = 0;
            }
        }
    }
    return state->heap ? state->heap : *(void **)((uint8_t *)Native_Sound() + 0x94);
}

void HeartGold_LoadBattleSoundState(int level)
{
    void *heap = STATE->heap;
    if (!heap)
        heap = *(void **)((uint8_t *)Native_Sound() + 0x94);
    Snd_Load(heap, level);
}

void HeartGold_DeleteBattleHeap(uint32_t id)
{
    BattleSound *state = STATE;
    if (id == 19 && state->heap) {
        /* Destroy first: sound disposal callbacks still reference this buffer. */
        Snd_Destroy(state->heap);
        GFL_Free(state->buffer);
        state->heap = 0;
        state->buffer = 0;
    }
    GFL_Delete(id);
}
