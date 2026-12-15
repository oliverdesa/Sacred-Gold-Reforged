/* Native service adapters for the pinned HG ROM; installed in internal builds. */
#include <stdint.h>
typedef int (*ArchiveProc)(void *, uint32_t);

#ifdef HEARTGOLD_SERVICES_TEST
extern int HG_LoadOverlay(uint32_t id, uint32_t mode);
extern void HG_UnloadOverlay(uint32_t id);
extern void *HG_MessageLoader(uint32_t mode, uint32_t narc, uint32_t bank, uint32_t heap);
extern uint32_t HG_DisableInterrupts(void);
extern void HG_RestoreInterrupts(uint32_t state);
extern void HG_InitArchive(void *archive);
extern void HG_SetArchiveProc(void *archive, ArchiveProc proc, uint32_t flags);
extern int HG_LoadArchive(void *archive, uint32_t base, uint32_t fat, uint32_t fat_size,
                          uint32_t fnt, uint32_t fnt_size, void *read, void *write);
extern int HG_OpenFileDirect(void *file, void *archive, uint32_t start, uint32_t end, uint32_t index);
extern uint32_t HG_MemoryArchive[24];
extern uint32_t HG_ReadPowerRegister(uint32_t reg, uint16_t *value);
extern uint32_t HG_OriginalBattleType;
extern uint32_t HG_SubMoney(uint32_t *profile, uint32_t amount);
#define ORIGINAL_BATTLE_TYPE HG_OriginalBattleType
#define MEMORY_STATE HG_MemoryArchive
#else
#define HG_LoadOverlay ((int (*)(uint32_t, uint32_t))0x02006FF9)
#define HG_UnloadOverlay ((void (*)(uint32_t))0x02006F7D)
#define HG_MessageLoader ((void *(*)(uint32_t, uint32_t, uint32_t, uint32_t))0x0200BAF9)
#define HG_DisableInterrupts ((uint32_t (*)(void))0x020D3A38)
#define HG_RestoreInterrupts ((void (*)(uint32_t))0x020D3A4C)
#define HG_InitArchive ((void (*)(void *))0x020D792C)
#define HG_SetArchiveProc ((void (*)(void *, ArchiveProc, uint32_t))0x020D7EBC)
#define HG_LoadArchive ((int (*)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, void *, void *))0x020D7AD0)
#define HG_OpenFileDirect ((int (*)(void *, void *, uint32_t, uint32_t, uint32_t))0x020D81C0)
#define MEMORY_STATE ((uint32_t *)0x021E6300)
#define HG_ReadPowerRegister ((uint32_t (*)(uint32_t, uint16_t *))0x020DB0B4)
#define ORIGINAL_BATTLE_TYPE (**(volatile uint32_t **)0x021E6110)
#define HG_SubMoney ((uint32_t (*)(uint32_t *, uint32_t))0x02029069)
#endif

uint32_t HeartGold_SubBattleMoney(uint32_t *profile, uint32_t amount)
{
    // HG's scripted trainer losses resume the story without charging money.
    if (ORIGINAL_BATTLE_TYPE == 0x801)
        return profile[5];
    return HG_SubMoney(profile, amount);
}

int HeartGold_LoadEngineOverlay(uint32_t id, uint32_t mode)
{
    if (id < 122 || id > 128 || mode > 2)
        return 0;
    /* 129 is the launch adapter; engine overlays become 130 through 136. */
    return HG_LoadOverlay(id + 8, mode);
}

void HeartGold_UnloadEngineOverlay(uint32_t id)
{
    if (id >= 122 && id <= 128)
        HG_UnloadOverlay(id + 8);
}

void *HeartGold_BattleMessageLoader(uint32_t mode, uint32_t narc,
                                  uint32_t bank, uint32_t heap)
{
    if (mode > 1 || narc != 26 || bank >= 726)
        return 0;
    if (bank == 619)
        return HG_MessageLoader(mode, 27, 730, heap); // HG trainer class names
    /* Native HG banks stay at 0..828; donor banks are appended to that NARC. */
    return HG_MessageLoader(mode, 27, bank + 829, heap);
}

int HeartGold_ReforgedDefaultOption(void)
{
    /* All three donor-only getters return true with an unconfigured save.
       HG has no corresponding option bit or story flags 0x16a/0x16b. */
    return 1;
}

int HeartGold_SoundHeapLevel(const void *heap)
{
    /* Same counter consumed by HG's NNS_SndHeapLoadState at 020c9c9c. */
    return ((const uint16_t *)heap)[6] - 1;
}

int HeartGold_CreateFileFromMemory(void *file, uint32_t data, uint32_t size)
{
    if (size > UINT32_MAX - data)
        return 0;
    uint32_t *state = MEMORY_STATE;
    void *archive = state + 1; /* HG FS_InitArchive clears exactly 92 bytes. */
    uint32_t interrupts = HG_DisableInterrupts();
    if (!state[0] || !(state[8] & 2)) {
        HG_InitArchive(archive);
        HG_SetArchiveProc(archive, (ArchiveProc)0x021E5AE1, UINT32_MAX);
        state[0] = HG_LoadArchive(archive, 0, 0, 0, 0, 0, 0, 0);
    }
    HG_RestoreInterrupts(interrupts);
    if (!state[0])
        return 0;
    return HG_OpenFileDirect(file, archive, data, data + size, 0);
}

uint32_t HeartGold_GetBattery(uint32_t *battery)
{
    uint16_t value;
    uint32_t result = HG_ReadPowerRegister(1, &value);
    if (!result && battery)
        *battery = value & 1;
    return result;
}
