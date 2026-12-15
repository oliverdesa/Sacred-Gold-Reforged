// ARM9 wire layouts, not host pointer layouts. Source: pinned pret BattleSetup
// and Platinum FieldBattleDTO. The engine still needs its native-call adapters.
#include <stdint.h>

typedef struct { uint32_t word[0x1D4 / 4]; } HeartGoldBattle;
typedef struct { uint32_t word[0x1C8 / 4]; } ReforgedBattle;
_Static_assert(sizeof(HeartGoldBattle) == 0x1D4, "HeartGold DTO size");
_Static_assert(sizeof(ReforgedBattle) == 0x1C8, "Reforged DTO size");

#define AT(dto, offset) ((dto)->word[(offset) / 4])
#ifndef HG_ALLOW_TRAINER_DOUBLES
#define HG_ALLOW_TRAINER_DOUBLES 1
#endif
#ifndef HG_ALLOW_TWO_OPPONENTS
#define HG_ALLOW_TWO_OPPONENTS 0
#endif
#ifndef HG_ALLOW_FACTORY
#define HG_ALLOW_FACTORY 0
#endif
#ifndef HG_ALLOW_LEAGUE
#define HG_ALLOW_LEAGUE 0
#endif
#ifndef HG_ALLOW_PARTNERS
#define HG_ALLOW_PARTNERS 0
#endif

static int map_weather(uint32_t hg)
{
    switch (hg) {
    case 0: return 0;  // clear
    case 1: return 2;  // rain
    case 2: return 3;  // heavy rain
    case 3: return 4;  // thunderstorm
    case 5: return 5;  // snow
    case 6: return 7;  // blizzard
    case 7: return 10; // sandstorm
    case 11:
    case 12: return 16; // darkness requiring Flash
    case 13: return 0;  // low light, no battle weather
    default: return -1; // undocumented HG weather needs a semantic mapping
    }
}

int HeartGold_PrepareBattle(const HeartGoldBattle *hg, ReforgedBattle *pt)
{
    int weather = map_weather(AT(hg, 0x174));
    uint32_t battle_type = AT(hg, 0);
#if HG_ALLOW_FACTORY
    uint32_t background = AT(hg, 0x14C);
    uint32_t terrain = AT(hg, 0x150);
    // HG Factory owns rental parties/results. Keep its Frontier/no-EXP flag.
    int factory = (battle_type == 0x81 || battle_type == 0x83)
        && background == 19 && terrain == 19;
    if (factory) {
        background = 6; // Supported indoor presentation; Factory scene is HG-only.
        terrain = 9;    // Indoor terrain semantics (Nature Power, Secret Power).
    }
#if HG_ALLOW_LEAGUE
    // The five HG League backgrounds need the same neutral gameplay mapping.
    if (battle_type == 1 && background >= 12 && background <= 16) {
        background = 6;
        terrain = 9;
    }
#endif
#endif
    // HG's scripted-loss flag belongs to its field continuation, not Pt's engine.
    // Keep it in the native DTO so a loss still heals and resumes the story.
    if (battle_type == 0x801)
        battle_type = 1;
    // HG and Pt share tutorial bit 10; the donor handles its scripted input.
    // Ordinary trainer doubles share flag 3 and all four native battler slots.
    // Flag 0x13 uses one player party and separate enemy parties in slots 1/3.
    // 0x4B keeps four separate parties and gives slot 2 to the NPC ally's AI.
    // shortcut: other facilities, link battles and special captures need mappings.
    if ((battle_type > 1 && battle_type != 0x400
#if HG_ALLOW_TRAINER_DOUBLES
        && battle_type != 3
#endif
#if HG_ALLOW_TWO_OPPONENTS
        && battle_type != 0x13
#endif
#if HG_ALLOW_PARTNERS
        && battle_type != 0x4B
#endif
#if HG_ALLOW_FACTORY
        && !factory
#endif
#if HG_ALLOW_FACTORY
        ) || background > 11 || terrain > 11 || weather < 0)
#else
        ) || AT(hg, 0x14C) > 11 || AT(hg, 0x150) > 11 || weather < 0)
#endif
        return 0;
    for (unsigned i = 0; i < sizeof(*pt) / sizeof(uint32_t); i++)
        pt->word[i] = hg->word[i];
    AT(pt, 0) = battle_type;
    AT(pt, 0x128) = 0; // Platinum Poketch is absent in HeartGold
    AT(pt, 0x148) = 0; // Platinum JournalEntry is absent in HeartGold
    AT(pt, 0x14C) = AT(hg, 0x148); // Pal Pad
#if HG_ALLOW_FACTORY
    AT(pt, 0x150) = background;
    AT(pt, 0x154) = terrain;
#else
    AT(pt, 0x150) = AT(hg, 0x14C); // background
    AT(pt, 0x154) = AT(hg, 0x150); // terrain
#endif
    // shortcut: HG map numbers are not Platinum map/text IDs. Use neutral IDs
    // until Johto locations have explicit Gen V presentation mappings.
    AT(pt, 0x158) = 0;
    AT(pt, 0x15C) = 0;
    AT(pt, 0x160) = AT(hg, 0x15C); // time of day
    AT(pt, 0x164) = 0; // no Platinum-specific map evolution method
    AT(pt, 0x168) = 1; // visited Contest Hall; only used by Platinum evolution UI
    AT(pt, 0x16C) = AT(hg, 0x168); // storage system contact met
    AT(pt, 0x174) = (uint32_t)weather;
    return 1;
}

void HeartGold_CommitBattle(HeartGoldBattle *hg, const ReforgedBattle *pt)
{
    // Party/profile/bag/pokedex objects retain their native pointers and are
    // updated by the engine's Pokemon bridge. Copy only mutable DTO scalars;
    // never replace HG's map, savings, bug-contest or ownership fields.
    AT(hg, 0x014) = AT(pt, 0x014); // battle outcome
    AT(hg, 0x138) = AT(pt, 0x138); // total turns
    AT(hg, 0x13C) = AT(pt, 0x13C); // fainted count
    AT(hg, 0x140) = AT(pt, 0x140); // total damage
    AT(hg, 0x170) = AT(pt, 0x170); // captured battler index
    AT(hg, 0x178) = AT(pt, 0x178); // leveled-up party mask
    AT(hg, 0x1B4) = AT(pt, 0x1B4); // elapsed turns
}
