#include "global.h"
#include "main.h"
#include "battle.h"
#include "battle_anim.h"
#include "frontier_util.h"
#include "battle_message.h"
#include "battle_tent.h"
#include "battle_factory.h"
#include "bg.h"
#include "swsh_summary_screen.h"
#include "bxpy.h"
#include "comfy_anim.h"
#include "contest.h"
#include "contest_effect.h"
#include "data.h"
#include "daycare.h"
#include "decompress.h"
#include "dma3.h"
#include "dynamic_placeholder_text_util.h"
#include "egg_hatch.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "international_string_util.h"
#include "item.h"
#include "item_icon.h"
#include "link.h"
#include "m4a.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "menu_specialized.h"
#include "trig.h"
#include "mon_markings.h"
#include "move_relearner.h"
#include "naming_screen.h"
#include "ow_abilities.h"
#include "party_menu.h"
#include "palette.h"
#include "pokeball.h"
#include "pokemon.h"
#include "pokemon_sprite_visualizer.h"
#include "pokemon_storage_system.h"
#include "pokemon_summary_screen.h"
#include "pokerus.h"
#include "region_map.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "swsh_graphics.h"
#include "swsh_utils.h"
#include "task.h"
#include "text.h"
#include "tv.h"
#include "util.h"
#include "window.h"
#include "constants/abilities.h"
#include "constants/battle_move_effects.h"
#include "constants/characters.h"
#include "constants/hold_effects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/party_menu.h"
#include "constants/region_map_sections.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#if SWSH_SUMMARY_SCREEN == TRUE
enum SWSHSkillsPageState
{
    SKILL_STATE_STATS,
    SKILL_STATE_IVS,
    SKILL_STATE_EVS,
};

#define PSS_TILEMAP_SIDE    32
#define PSS_BUFFER_SIZE     (PSS_TILEMAP_SIDE * PSS_TILEMAP_SIDE)

#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
#define SUMMARY_GRAPH_CENTER_X      80
#define SUMMARY_GRAPH_CENTER_Y      81
#define SUMMARY_GRAPH_TOP_Y         (SUMMARY_GRAPH_CENTER_Y - 35)
#define SUMMARY_GRAPH_BOTTOM_Y      (SUMMARY_GRAPH_CENTER_Y + 30)
#define SUMMARY_GRAPH_HEIGHT        (SUMMARY_GRAPH_BOTTOM_Y - SUMMARY_GRAPH_TOP_Y + 1)
// Char base 0, above the BG0 window tiles
#define SUMMARY_GRAPH_FILL_TILE     384
#define SUMMARY_GRAPH_FILL_PALETTE  1
#define SUMMARY_GRAPH_FILL_PIXELS   0xBBBBBBBB // color 11
#define GRAPH_BLEND_EVA             11
#define GRAPH_BLEND_EVB             6
#define CONDITIONS_TASK_DRAW_GRAPH  3
#define SHIFT_RIGHT_ADJUSTED(n, s)  (((n) >> (s)) + (((n) >> ((s) - 1)) & 1))

static const u8 sSummaryConditionToLineLength[MAX_CONDITION + 1] =
{
     4,  5,  6,  7,  8,  9,  9, 10, 10, 11, 11, 12, 12, 13, 13, 13,
    13, 14, 14, 14, 14, 15, 15, 15, 15, 16, 16, 16, 16, 16, 16, 17,
    17, 17, 17, 17, 17, 18, 18, 18, 18, 18, 18, 19, 19, 19, 19, 19,
    19, 19, 19, 20, 20, 20, 20, 20, 20, 20, 20, 21, 21, 21, 21, 21,
    21, 21, 21, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 23, 23, 23,
    23, 23, 23, 23, 23, 23, 23, 24, 24, 24, 24, 24, 24, 24, 24, 24,
    24, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 26, 26, 26,
    26, 26, 26, 26, 26, 26, 26, 26, 26, 27, 27, 27, 27, 27, 27, 27,
    27, 27, 27, 27, 27, 27, 27, 28, 28, 28, 28, 28, 28, 28, 28, 28,
    28, 28, 28, 28, 28, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29,
    29, 29, 29, 29, 29, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
    30, 30, 30, 30, 30, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31,
    31, 31, 31, 31, 31, 31, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32,
    32, 32, 32, 32, 32, 32, 32, 32, 33, 33, 33, 33, 33, 33, 33, 33,
    33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 34, 34, 34, 34, 34,
    34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 34, 35
};
#endif

// Switch prompt (move select)
#define PSS_LABEL_WINDOW_PROMPT_SWITCH      0

// Moves screen
#define PSS_LABEL_WINDOW_MOVES_POWER_ACC    1 // Also contains the power and accuracy values

// Above/below the pokemon's portrait (right)
#define PSS_LABEL_WINDOW_PORTRAIT_INFO      2

// Button prompt on the prompt bar: cancel/rename, IV/EV/stats views and the moves pages prompt
#define PSS_LABEL_WINDOW_PROMPT             3

#define PSS_LABEL_WINDOW_END                4

// Dynamic fields for the Pokémon Info page
#define PSS_DATA_WINDOW_INFO_ITEM           0
#define PSS_DATA_WINDOW_INFO_SPECIES        1
// #define PSS_DATA_WINDOW_INFO_OT_OTID 3

// Dynamic fields for the Pokémon Skills page
#define PSS_DATA_WINDOW_SKILLS_STATS        0
#define PSS_DATA_WINDOW_SKILLS_ABILITY      1

// Dynamic fields for the Battle Moves page
#define PSS_DATA_WINDOW_MOVE_DESCRIPTION    0

// Dynamic fields for the Pokémon Memo page
#define PSS_DATA_WINDOW_MEMO_NOTE           0
#define PSS_DATA_WINDOW_MEMO_EXP            1

// Guard page data windows, which are indices into sMonSummaryScreen->windowIds
#define PSS_DATA_WINDOW_COUNT               2

#define MOVE_SLOT_COUNT                     5
#define MOVE_SLOT_SPRITES_COUNT             5
#define MOVE_SLOT_SPRITE_WIDTH              32
#define MOVE_SLOT_SPRITE_HEIGHT             16
#define MOVE_SLOT_SPRITE_TILES_W            (MOVE_SLOT_SPRITE_WIDTH / TILE_WIDTH)
#define MOVE_SLOT_SPRITE_TILES_H            (MOVE_SLOT_SPRITE_HEIGHT / TILE_HEIGHT)
#define MOVE_SLOT_NAME_SPRITES              3
#define MOVE_SLOT_PP_SPRITE                 4
#define PSS_DMA3_COPY32                     1 // DMA_REQUEST_COPY32 in dma3_manager.c
#define PIXEL_BITS_4BPP                     4
#define MOVE_FRAME_SPRITES_COUNT            10
#define DYNAMAX_LEVEL_SPRITES_COUNT         10
#define CONTEST_HEARTS_PER_ROW              4
#define CONTEST_HEART_ROWS                  (MAX_CONTEST_MOVE_HEARTS / CONTEST_HEARTS_PER_ROW)
#define CONTEST_HEART_STATS                 2 // appeal, jam
#define CONTEST_HEART_SPRITES_COUNT         (CONTEST_HEART_STATS * CONTEST_HEART_ROWS)
#define CONTEST_HEART_FRAMES                (CONTEST_HEART_STATS * CONTEST_HEARTS_PER_ROW)
#define CONTEST_HEART_FRAME_TILES           4
#define MON_CHARACTERISTIC_COUNT            (6 * 5)

// Default font, see PrintTextOnWindow
#define PSS_DEFAULT_FONT                    FONT_SHORT_NARROW
// for the spriteIds field in PokemonSummaryScreenData
enum SwShSummarySprites
{
    SWSH_SPRITE_ARR_ID_MON,
    SWSH_SPRITE_ARR_ID_SHADOW,
    SWSH_SPRITE_ARR_ID_BALL,
    SWSH_SPRITE_ARR_ID_STATUS,
    SWSH_SPRITE_ARR_ID_GENDER,
    SWSH_SPRITE_ARR_ID_GIGANTAMAX,
    SWSH_SPRITE_ARR_ID_ARROW_LEFT,
    SWSH_SPRITE_ARR_ID_ARROW_RIGHT,
    // all sprites below are considered "page-specific" and will be hidden when switching pages
    SWSH_SPRITE_ARR_ID_POKERUS_CURED,
    SWSH_SPRITE_ARR_ID_ITEM,
    SWSH_SPRITE_ARR_ID_SHINY,
    SWSH_SPRITE_ARR_ID_FRIENDSHIP,
    SWSH_SPRITE_ARR_ID_CATEGORY,
    SWSH_SPRITE_ARR_ID_HP_GRADE,
    SWSH_SPRITE_ARR_ID_ATK_GRADE,
    SWSH_SPRITE_ARR_ID_DEF_GRADE,
    SWSH_SPRITE_ARR_ID_SPA_GRADE,
    SWSH_SPRITE_ARR_ID_SPD_GRADE,
    SWSH_SPRITE_ARR_ID_SPE_GRADE,
    SWSH_SPRITE_ARR_ID_TERA_TYPE,
    SWSH_SPRITE_ARR_ID_TYPE, // 2 for mon types, 5 for move types(4 moves and 1 to learn), used interchangeably, because mon types and move types aren't shown on the same screen
    SWSH_SPRITE_ARR_ID_MOVE_SLOT = SWSH_SPRITE_ARR_ID_TYPE + TYPE_ICON_SPRITE_COUNT,
    SWSH_SPRITE_ARR_ID_MOVE_CURSOR = SWSH_SPRITE_ARR_ID_MOVE_SLOT + (MOVE_SLOT_SPRITES_COUNT * MOVE_SLOT_COUNT),
    SWSH_SPRITE_ARR_ID_MOVE_FRAME = SWSH_SPRITE_ARR_ID_MOVE_CURSOR + 1,
    SWSH_SPRITE_ARR_ID_DYNAMAX_LEVEL = SWSH_SPRITE_ARR_ID_MOVE_FRAME + MOVE_FRAME_SPRITES_COUNT,
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    SWSH_SPRITE_ARR_ID_CONTEST_CATEGORY = SWSH_SPRITE_ARR_ID_DYNAMAX_LEVEL + DYNAMAX_LEVEL_SPRITES_COUNT,
    SWSH_SPRITE_ARR_ID_MAX_COND_SPARKLE = SWSH_SPRITE_ARR_ID_CONTEST_CATEGORY + CONTEST_CATEGORIES_COUNT,
    SWSH_SPRITE_ARR_ID_CONTEST_HEARTS = SWSH_SPRITE_ARR_ID_MAX_COND_SPARKLE + CONTEST_CATEGORIES_COUNT,
    SWSH_SPRITE_ARR_ID_COUNT = SWSH_SPRITE_ARR_ID_CONTEST_HEARTS + CONTEST_HEART_SPRITES_COUNT,
#else
    SWSH_SPRITE_ARR_ID_COUNT = SWSH_SPRITE_ARR_ID_DYNAMAX_LEVEL + DYNAMAX_LEVEL_SPRITES_COUNT,
#endif
};

#define STATUS_ICON_X               205
#define STATUS_ICON_Y               16
#define STATUS_ICON_FADE_Y_OFFSET   1   // 1px offset to fully cover mon level text

#define STATUS_ICON_FADE_LEVELS     16  // 0 = opaque, STATUS_ICON_FADE_LEVELS = fully transparent
#define STATUS_ICON_FADE_FRAMES     48
#define STATUS_ICON_SHOW_FRAMES     120
#define STATUS_ICON_HIDE_FRAMES     120

STATIC_ASSERT(STATUS_ICON_SHOW_FRAMES <= 0xFFFF
            && STATUS_ICON_HIDE_FRAMES <= 0xFFFF, StatusFadeHoldFitsTimer);
STATIC_ASSERT(STATUS_ICON_FADE_FRAMES > 0
            && STATUS_ICON_FADE_FRAMES <= 0xFFFF, StatusFadeLengthNonZero);

enum StatusFadePhase
{
    STATUS_FADE_SHOW,
    STATUS_FADE_OUT,
    STATUS_FADE_HIDE,
    STATUS_FADE_IN,
};

// Page transitions: each phase lasts (PSS_FADE_MAX / PSS_FADE_STEP) frames
#define PSS_FADE_MAX                16
#define PSS_FADE_STEP               4

#define PSS_BLDCNT_TEXT             (BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 \
                                   | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD)
#define PSS_BLDCNT_PANEL            (BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD)
#define PSS_BLDCNT_GRAPH            (BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3)
#define PSS_BLDCNT_STATUS           (BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 \
                                   | BLDCNT_TGT2_BD | BLDCNT_EFFECT_BLEND)

// Tile sizes and positions of the BG1 pieces, see box_*.bin
#define BOX_WIDTH                   20
#define BOX_HELD_ITEM_TOP           12
#define BOX_HELD_ITEM_HEIGHT        7
#define BOX_ABILITY_TOP             11
#define BOX_ABILITY_HEIGHT          5
#define BOX_DYNAMAX_HEIGHT          2

// Bg of the Switch prompt on the move info panel, hide when moves can't be switched
#define SWITCH_CORNER_LEFT          23
#define SWITCH_CORNER_TOP           12
#define SWITCH_CORNER_WIDTH         7
#define SWITCH_CORNER_HEIGHT        3

#define HELD_ITEM_DESC_LENGTH       200

#define PAGE_INDICATOR_SLOTS        4
#define PAGE_INDICATOR_FIRST_COL    1
#define PAGE_INDICATOR_ROW          1
#define PAGE_INDICATOR_ICON_SIZE    2   // tiles
#define PAGE_ARROW_LEFT_X           4
#define PAGE_ARROW_RIGHT_X          76
#define PAGE_ARROW_Y                16
#define PAGE_ARROW_SLOT_WIDTH       8   // px each missing icon slot pulls an arrow in
#define PAGE_ARROW_FRAMES           2
#define PAGE_ARROW_FRAME_TILES      2
#define PAGE_ARROW_NUDGE            4
#define PAGE_ARROW_NUDGE_FRAMES     12

static EWRAM_DATA struct PokemonSummaryScreenData
{
    /*0x00*/ union {
        struct Pokemon *mons;
        struct BoxPokemon *boxMons;
    } monList;
    /*0x04*/ MainCallback callback;
    /*0x08*/ struct Sprite *markingsSprite;
    /*0x0C*/ void *markingComboTilesPtr;
    /*0x10*/ struct Pokemon currentMon;
    /*0x70*/ struct PokeSummary
    {
        enum Species species; // 0x0
        enum Species species2; // 0x2
        u8 isEgg:1; // 0x4
        u8 isShiny:1;
        u8 padding:6;
        u8 level; // 0x5
        u8 ribbonCount; // 0x6
        u8 ailment; // 0x7
        u8 abilityNum; // 0x8
        u8 metLocation; // 0x9
        u8 metLevel; // 0xA
        u8 metGame; // 0xB
        u32 pid; // 0xC
        u32 exp; // 0x10
        enum Move moves[MAX_MON_MOVES]; // 0x14
        u8 pp[MAX_MON_MOVES]; // 0x1C
        u16 currentHP; // 0x20
        u16 maxHP; // 0x22
        u16 atk; // 0x24
        u16 def; // 0x26
        u16 spatk; // 0x28
        u16 spdef; // 0x2A
        u16 speed; // 0x2C
        enum Item item; // 0x2E
        u16 friendship; // 0x30
        u8 OTGender; // 0x32
        u8 nature; // 0x33
        u8 ppBonuses; // 0x34
        u8 sanity; // 0x35
        u8 OTName[17]; // 0x36
        u32 OTID; // 0x48
        enum Type teraType;
        u8 mintNature;
        u8 ivHp;
        u8 ivAtk;
        u8 ivDef;
        u8 ivSpatk;
        u8 ivSpdef;
        u8 ivSpeed;
        u8 evHp;
        u8 evAtk;
        u8 evDef;
        u8 evSpatk;
        u8 evSpdef;
        u8 evSpeed; // 0x56
    } summary;
    u16 bg3TilemapBuffers[PSS_BUFFER_SIZE];
    u16 bg2TilemapBuffer[PSS_BUFFER_SIZE];
    u16 bg1TilemapBuffer[PSS_BUFFER_SIZE];
    u16 bg0TilemapBuffer[PSS_BUFFER_SIZE];
    u8 mode;
    bool8 isBoxMon;
    u8 curMonIndex;
    u8 maxMonIndex;
    u8 currPageIndex;
    u8 minPageIndex;
    u8 maxPageIndex;
    bool8 lockMonFlag; // This is used to prevent the player from changing Pokémon in the move deleter select, etc, but it is not needed because the input is handled differently there
    u16 newMove;
    u8 firstMoveIndex;
    u8 secondMoveIndex;
    bool8 lockMovesFlag; // This is used to prevent the player from changing position of moves in a battle or when trading.
    u8 hasRelearnableMoves;
    u8 windowIds[PSS_DATA_WINDOW_COUNT];
    u8 spriteIds[SWSH_SPRITE_ARR_ID_COUNT];
    s16 switchCounter; // Used for various switch statement cases that decompress/load graphics or Pokémon data
    u16 monAnimTimer; // tracks time between re-playing mon anims
    u8 monAnimPlayed; // tracks if anim has been played at least once
    u8 heldMoveSlot; // move slot lifted during the switch-move animation, MOVE_SLOT_COUNT when none
    u32 heldMoveSlotAnimId; // comfy anim driving the lifted slot, INVALID_COMFY_ANIM when none
    u32 cursorAnimId; // comfy anim driving the move cursor's slot-to-slot slide, INVALID_COMFY_ANIM when unallocated
    u32 cursorBobAnimId; // comfy anim driving the move cursor's idle bob, INVALID_COMFY_ANIM when unallocated
    u32 pageArrowAnimIds[2]; // comfy anims driving the page arrow nudges, INVALID_COMFY_ANIM when unallocated
    bool8 moveInfoShown; // BG1 move-info panel is on screen on a moves page
    const u8 *promptText;       // last printed text on prompt bar, valid only while promptCached
    bool8 promptCached;
    u8 heldItemDescFontId;
    u8 heldItemDesc[HELD_ITEM_DESC_LENGTH];
    // mon switch: vars for staging and swap
    bool8 deferDraw;            // during mon switch, text prints and copies are recorded, not sent to VRAM
    u32 windowsToCopy;          // windows to copy at swap, bit per window id
    u8 bgsToCopy;               // BG tilemaps to schedule at swap, bit per BG
    u8 moveNameCanvasId;
    u8 movePpCanvasId;
    u8 stagedBallSpriteId;      // invisible new ball, SPRITE_NONE when ball is unchanged
    u8 stagedItemSpriteId;      // invisible new held item icon, SPRITE_NONE when none staged
    bool8 stagedItemRemove;     // if new mon holds nothing, drop old icon at swap
    u16 stagedItemTag;
#if SWSH_SUMMARY_STATUS_ICON_FADE
    bool8 statusFadePaused;     // a transition owns BLDALPHA
    u16 statusFadeTimer;        // frames into the current phase
    u8 statusFadePhase;
    u8 statusFadeLevel;
    u8 statusFadeAppliedLevel;
    bool8 statusFadeSuspended;  // conditions page drives BLDALPHA itself
#endif
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    struct ConditionGraph conditionGraph;
    u8 graphAlpha;              // BLDALPHA eva of the conditions graph
    struct Sprite *conditionSparkles[MAX_CONDITION_SPARKLES];
#endif
} *sMonSummaryScreen = NULL;

static EWRAM_DATA u8 sMoveSlotToReplace = 0;
ALIGNED(4) static EWRAM_DATA u8 sAnimDelayTaskId = 0;

// forward declarations
static bool8 LoadGraphics(void);
static void CB2_InitSummaryScreen(void);
static void InitBGs(void);
static bool8 DecompressGraphics(void);
static void CopyMonToSummaryStruct(struct Pokemon *);
static void ExtractMonDataToSummaryStruct(struct Pokemon *);
static void CloseSummaryScreen(u8);
static void Task_HandleInput(u8);
static void ChangeSummaryPokemon(u8, s8);
static void Task_ChangeSummaryMon(u8);
static s8 AdvanceMonIndex(s8);
static s8 AdvanceMultiBattleMonIndex(s8);
static bool8 IsValidToViewInMulti(struct Pokemon *);
static void ChangePage(u8, s8);
static void TryDrawExperienceProgressBar(void);
static void SwitchToMoveSelection(u8);
static void Task_HandleInput_MoveSelect(u8);
static bool8 HasMoreThanOneMove(void);
static void ChangeSelectedMove(s16 *, s8, u8 *);
static void CloseMoveSelectMode(u8);
static void SwitchToMovePositionSwitchMode(u8);
static void Task_HandleInput_MoveSwitch(u8);
static void ExitMovePositionSwitchMode(u8, bool8);
static void LiftMoveSlot(u8);
static void DropMoveSlot(u8);
static void SetMoveSlotSpritesRow(u8, u8);
static void SwapMoveSlotSpriteIds(u8, u8);
static void SnapCursorToSlot(void);
static void AnimateLiftedSlotToTarget(void);
static void SwapMonMoves(struct Pokemon *, enum MoveSlot, enum MoveSlot);
static void SwapBoxMonMoves(struct BoxPokemon *, enum MoveSlot, enum MoveSlot);
static void Task_SetHandleReplaceMoveInput(u8);
static void Task_HandleReplaceMoveInput(u8);
static bool8 CanReplaceMove(void);
static void ShowCantForgetHMsWindow(u8);
static void Task_HandleInputCantForgetHMsMoves(u8);
static void DrawExperienceProgressBar(struct Pokemon *);
static void ResetWindows(void);
static void PrintMonPortraitInfo(void);
static void PrintNotEggInfo(void);
static void PrintEggInfo(void);
static void PrintEggStepsRemaining(void);
static void LoadGenderGfx(void);
static void CreateGenderSprite(struct Pokemon *, enum Species);
static void CreateGigantamaxSprite(void);
static void PrintTextOnWindowWithFont(u8, const u8 *, u8, u8, u8, u8, u32);
static void PrintBarPrompt(const u8 *);
static void PrintPagePrompt(u8);
static void PrintPagePrompts(void);
static void PutPageWindowTilemaps(u8);
static void ClearPageWindowTilemaps(u8);
static void RemoveWindowByIndex(u8);
static void PrintPageSpecificText(u8);
static void DestroyTextPrinterTask(u8);
static void CreateTextPrinterTask(u8);
static void PrintInfoPageText(void);
static void Task_PrintInfoPage(u8);
static void PrintMonOTName(void);
static void PrintMonOTID(void);
static void PrintMonNature(void);
static void PrintMonDexNumberSpecies(void);
static void PrintMonAbilityName(void);
static void PrintMonAbilityDescription(void);
static void BufferMonTrainerMemo(void);
static void BufferNatureString(u8);
static void GetMetLevelString(u8 *);
static bool8 DoesMonOTMatchOwner(void);
static bool8 DidMonComeFromGBAGames(void);
static bool8 IsInGamePartnerMon(void);
static void PrintEggState(void);
static void Task_PrintSkillsPage(u8);
static void PrintHeldItemInfo(void);
static void PrintStatValues(u8);
static void ClearPageWindowBuffers(void);
static void SummaryScheduleBgCopy(u8);
static const u8 *GetPagePromptText(u8);
static void StageCaughtBallSprite(struct Pokemon *);
static void SwapCaughtBallSprite(void);
static void StageHeldItemSprite(void);
static void SwapHeldItemSprite(void);
static void PrintSkillsPageText(void);
static void PrintStatLabels(void);
static void PrintExpPointsNextLevel(void);
static void PrintBattleMoves(void);
static void Task_PrintBattleMoves(u8);
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
static void PrintConditionsPageText(void);
static void Task_PrintConditionsPage(u8);
static void StartConditionGraphMorph(void);
static void CloseConditionsPage(void);
static void CreateConditionsPageCategoryIcons(void);
static void DestroyContestCategoryIcons(void);
static void ShowContestHearts(enum Move);
static void DestroyContestHearts(void);
static void CreateSheenSparkleSprites(void);
static void DestroySheenSparkleSprites(void);
static void SpriteCB_SheenSparkle(struct Sprite *);
static void SpriteCB_MaxCondSparkle(struct Sprite *);
static void CreateMaxConditionSparkles(void);
static void DestroyMaxConditionSparkles(void);
#endif
static void PrintContestMovesPageText(void);
static void Task_PrintContestMoves(u8);
static void PrintMemoPageText(void);
static void Task_PrintMemoPage(u8);
static void PrintMoveNameAndPP(enum MoveSlot);
static void StageMoveSlotText(u8);
static void CopyMoveSlotCanvasesToSprites(void);
static void PrintMoveDescription(enum Move);
static void PrintNewMoveDetailsOrCancelText(void);
static void PrintHMMovesCantBeForgotten(void);
static void ResetSpriteIds(void);
static void SetSpriteInvisibility(u8, bool8);
static void HidePageSpecificSprites(void);
static void SetTypeIcons(void);
static void SetTypeSpritePosAndPal(u8, u8, u8, u8);
static void CreateMoveTypeIcons(void);
static void SetMonTypeIcons(void);
static void SetMoveTypeIcons(void);
static void SetContestMoveTypeIcons(void);
static void SetNewMoveTypeIcon(void);
static void SwapMovesTypeSprites(enum MoveSlot, enum MoveSlot);
static u8 LoadMonGfxAndSprite(struct Pokemon *, s16 *);
static void LoadMonGfx(void);
static void LoadMonPaletteAndTemplate(void);
static u8 CreateMonSprite(struct Pokemon *);
static void SpriteCB_Pokemon(struct Sprite *);
static void StopPokemonAnimations(void);
static void CreateMonMarkingsSprite(struct Pokemon *);
static void UpdateMonMarkingsSprite(struct Pokemon *);
static void CreateCaughtBallSprite(struct Pokemon *);
static void RefreshInfoPageItemTilemap(void);
static void CreateDynamaxLevelSprites(void);
static void DestroyDynamaxLevelSprites(void);
static void CreateHeldItemSprite(void);
static void DestroyHeldItemIconSprite(void);
static void CreateStatusSprite(void);
static void CreateCursorSprite(void);
static void DestroyCursorSprite(void);
static void SpriteCB_Cursor(struct Sprite *);
static void CreateMoveSlotSprites(void);
static void DestroyMoveSlotSprites(void);
static void UpdateMoveSlotVisibility(void);
static void UpdateMoveSlotPalette(void);
static void SummaryScreen_DestroyAnimDelayTask(void);
static void SetShinySprite(void);
static void SetPokerusCuredSprite(void);
static void HandleStatusSprite(struct Pokemon *);
static u32 GetStatusIcon(struct Pokemon *);
static void SetSummaryBlendRegs(void);
#if SWSH_SUMMARY_STATUS_ICON_FADE
static void UpdateStatusIconFade(void);
static void ApplyStatusIconFadeLevel(void);
static void ResetStatusIconFade(void);
#endif
#if SWSH_SUMMARY_STATUS_ICON_FADE && SWSH_SUMMARY_SHOW_CONTEST_PAGES
static void SetStatusIconFadeSuspended(bool32);
#endif
static u8 AddWindowFromTemplateList(const struct WindowTemplate*, u8);
static void ClearCancelText(void);
static void Task_ShowMoveInfo(u8);
static void Task_HideMoveInfo(u8);
static void Task_PageFade(u8);
static void Task_MoveIconFade(u8);
static struct Sprite *GetFocusedMoveTypeIcon(void);
static void BlendMoveTypeIcons(u8, struct Sprite *);
static void SwapPage(u8, bool32);
static void FinishPageSwap(bool32);
static void LoadPageBg1Map(u8);
static bool32 IsBg1Shown(u8);
static void DrawPageIndicator(u8);
static void CreatePageArrows(void);
static void UpdatePageArrowVisibility(void);
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
static void SetGraphBlend(u8);
#endif
static void SpriteCB_PageArrow(struct Sprite *);
static void ShowCategoryIcon(enum Move);
static void DestroyCategoryIcon(void);
static void DestroySpriteInArray(u8);
static void ChangeSummaryState(s16*, u8);
static void DrawNextSkillsButtonPrompt(u8);
static void PrintStats(u8 mode);
static void SetFriendshipSprite(void);
static void TrySetInfoPageIcons(void);
static void RunMonAnimTimer(void);
static bool32 ShouldShowMoveRelearner(void);
static bool32 ShouldShowRename(void);
static void CB2_ReturnToSummaryScreenFromNamingScreen(void);
static void CB2_PssChangePokemonNickname(void);
static void UpdateMoveRelearnerState(void);
static void PrintRightAlignedPrompt(u8, const u8 *, int, u8);

// const rom data

static const u8 sMemoNatureTextColor[]          = _("{COLOR LIGHT_BLUE}{SHADOW DYNAMIC_COLOR1}");
static const u8 sMemoMiscTextColor[]            = _("{COLOR}{04}{SHADOW}{03}");
static const u8 sStatsHPLayout[]                = _("{DYNAMIC 0}/{DYNAMIC 1}");
static const u8 sStatsHPIVEVLayout[]            = _("{DYNAMIC 0}");
static const u8 sMovesPPLayout[]                = _("{DYNAMIC 0}/{DYNAMIC 1}");
static const u8 sEggStepsLayout[]               = _("{DYNAMIC 0} steps");

static const u8 sText_Empty[]                   = _("");
static const u8 sText_Cancel[]                  = _("Cancel");
static const u8 sText_Lv[]                      = _("Lv.");
static const u8 sText_HP_Title[]                = _("HP");
static const u8 sText_Attack_Title[]            = _("Attack");
static const u8 sText_Defense_Title[]           = _("Defense");
static const u8 sText_SpAtk_Title[]             = _("Sp. Atk");
static const u8 sText_SpDef_Title[]             = _("Sp. Def");
static const u8 sText_Speed_Title[]             = _("Speed");
static const u8 sText_Exp[]                     = _("Exp.");
static const u8 sText_NextLv[]                  = _("Next Lv.");
static const u8 sText_RentalPkmn[]              = _("Rental Pokémon");
static const u8 sText_None[]                    = _("None");
static const u8 sText_Egg[]                     = _("Egg");
static const u8 sText_Nature[]                  = _("{DYNAMIC 0}{DYNAMIC 2}{DYNAMIC 1}{DYNAMIC 5}");
static const u8 sText_MintNature[]              = _("{DYNAMIC 0}{DYNAMIC 2} {EMOJI_LEAF}{DYNAMIC 1}");
static const u8 sText_QuestionMark[]            = _("?");

// Trainer Memo page texts
static const u8 sText_MemoNature[]              = _("{DYNAMIC 0}{DYNAMIC 2}{DYNAMIC 1}{DYNAMIC 5} by nature");
static const u8 sText_MemoMet[]                 = _("Met when it was {LV_2}. {DYNAMIC 1}{DYNAMIC 3}{DYNAMIC 1}\nLocation: {DYNAMIC 0}{DYNAMIC 4}{DYNAMIC 1}");
static const u8 sText_MemoHatched[]             = _("Hatched from an egg\nLocation: {DYNAMIC 0}{DYNAMIC 4}{DYNAMIC 1}");
static const u8 sText_MemoTraded[]              = _("Met in a trade");
static const u8 sText_MemoFateful[]             = _("Met in a fateful encounter\nat {LV_2}. {DYNAMIC 1}{DYNAMIC 3}{DYNAMIC 1}");
static const u8 sText_MemoProbablyMet[]         = _("Seems to have met at {LV_2}. {DYNAMIC 1}{DYNAMIC 3}{DYNAMIC 1}\nLocation: {DYNAMIC 0}{DYNAMIC 4}{DYNAMIC 1}");
static const u8 sText_MemoMetSomewhere[]        = _("Met somewhere at {LV_2}. {DYNAMIC 1}{DYNAMIC 3}{DYNAMIC 1}");
static const u8 sText_MemoHatchedSomewhere[]    = _("Hatched from an egg\nsomewhere.");

// Characteristics
static const u8 sCharacteristic_HP_0[]          = _("Loves to eat");
static const u8 sCharacteristic_HP_1[]          = _("Takes plenty of siestas");
static const u8 sCharacteristic_HP_2[]          = _("Nods off a lot");
static const u8 sCharacteristic_HP_3[]          = _("Scatters things often");
static const u8 sCharacteristic_HP_4[]          = _("Likes to relax");

static const u8 sCharacteristic_Atk_0[]         = _("Proud of its power");
static const u8 sCharacteristic_Atk_1[]         = _("Likes to thrash about");
static const u8 sCharacteristic_Atk_2[]         = _("A little quick tempered");
static const u8 sCharacteristic_Atk_3[]         = _("Likes to fight");
static const u8 sCharacteristic_Atk_4[]         = _("Quick tempered");

static const u8 sCharacteristic_Def_0[]         = _("Sturdy body");
static const u8 sCharacteristic_Def_1[]         = _("Capable of taking hits");
static const u8 sCharacteristic_Def_2[]         = _("Highly persistent");
static const u8 sCharacteristic_Def_3[]         = _("Good endurance");
static const u8 sCharacteristic_Def_4[]         = _("Good perseverance");

static const u8 sCharacteristic_Speed_0[]       = _("Likes to run");
static const u8 sCharacteristic_Speed_1[]       = _("Alert to sounds");
static const u8 sCharacteristic_Speed_2[]       = _("Impetuous and silly");
static const u8 sCharacteristic_Speed_3[]       = _("Somewhat of a clown");
static const u8 sCharacteristic_Speed_4[]       = _("Quick to flee");

static const u8 sCharacteristic_SpAtk_0[]       = _("Highly curious");
static const u8 sCharacteristic_SpAtk_1[]       = _("Mischievous");
static const u8 sCharacteristic_SpAtk_2[]       = _("Thoroughly cunning");
static const u8 sCharacteristic_SpAtk_3[]       = _("Often lost in thought");
static const u8 sCharacteristic_SpAtk_4[]       = _("Very finicky");

static const u8 sCharacteristic_SpDef_0[]       = _("Strong willed");
static const u8 sCharacteristic_SpDef_1[]       = _("Somewhat vain");
static const u8 sCharacteristic_SpDef_2[]       = _("Strongly defiant");
static const u8 sCharacteristic_SpDef_3[]       = _("Hates to lose");
static const u8 sCharacteristic_SpDef_4[]       = _("Somewhat stubborn");

static const u8 *const sMonCharacteristicTable[MON_CHARACTERISTIC_COUNT] = {
    // HP
    sCharacteristic_HP_0,
    sCharacteristic_HP_1,
    sCharacteristic_HP_2,
    sCharacteristic_HP_3,
    sCharacteristic_HP_4,
    // Attack
    sCharacteristic_Atk_0,
    sCharacteristic_Atk_1,
    sCharacteristic_Atk_2,
    sCharacteristic_Atk_3,
    sCharacteristic_Atk_4,
    // Defense
    sCharacteristic_Def_0,
    sCharacteristic_Def_1,
    sCharacteristic_Def_2,
    sCharacteristic_Def_3,
    sCharacteristic_Def_4,
    // Speed
    sCharacteristic_Speed_0,
    sCharacteristic_Speed_1,
    sCharacteristic_Speed_2,
    sCharacteristic_Speed_3,
    sCharacteristic_Speed_4,
    // Sp. Atk
    sCharacteristic_SpAtk_0,
    sCharacteristic_SpAtk_1,
    sCharacteristic_SpAtk_2,
    sCharacteristic_SpAtk_3,
    sCharacteristic_SpAtk_4,
    // Sp. Def
    sCharacteristic_SpDef_0,
    sCharacteristic_SpDef_1,
    sCharacteristic_SpDef_2,
    sCharacteristic_SpDef_3,
    sCharacteristic_SpDef_4,
};

// bg gfx
static const u32 sSummaryScreen_Gfx[]                = INCGFX_U32("graphics/summary_screen/swsh/tiles.png", ".4bpp.smol");
static const u16 sSummaryScreen_Pal[]                = INCGFX_U16("graphics/summary_screen/swsh/tiles.png", ".gbapal");
static const u32 sSummaryBg2_Tilemap[]               = INCGFX_U32("graphics/summary_screen/swsh/bg2.bin", ".smolTM");
static const u32 sSummaryBg3_Tilemap[]               = INCGFX_U32("graphics/summary_screen/swsh/bg3.bin", ".smolTM");
static const u32 sSummaryPage_Info_Tilemap[]         = INCGFX_U32("graphics/summary_screen/swsh/page_info.bin", ".smolTM");
static const u32 sSummaryPage_Skills_Tilemap[]       = INCGFX_U32("graphics/summary_screen/swsh/page_skills.bin", ".smolTM");
static const u32 sSummaryPage_BattleMoves_Tilemap[]  = INCGFX_U32("graphics/summary_screen/swsh/page_battle_moves.bin", ".smolTM");
static const u32 sSummaryPage_ContestMoves_Tilemap[] = INCGFX_U32("graphics/summary_screen/swsh/page_contest_moves.bin", ".smolTM");
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
static const u32 sSummaryPage_Conditions_Tilemap[]   = INCGFX_U32("graphics/summary_screen/swsh/page_conditions.bin", ".smolTM");
#endif
static const u32 sSummaryPage_Memo_Tilemap[]         = INCGFX_U32("graphics/summary_screen/swsh/page_memo.bin", ".smolTM");
static const u32 sBoxHeldItem_Tilemap[]              = INCGFX_U32("graphics/summary_screen/swsh/box_held_item.bin", ".smolTM");
static const u32 sBoxAbility_Tilemap[]               = INCGFX_U32("graphics/summary_screen/swsh/box_ability.bin", ".smolTM");
#if SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL
static const u32 sBoxDynamax_Tilemap[]               = INCGFX_U32("graphics/summary_screen/swsh/box_dynamax.bin", ".smolTM");
#endif

// sprite gfx
static const u32 sTeraTypes_Gfx[]                   = INCGFX_U32("graphics/summary_screen/swsh/tera_types.png", ".4bpp.smol");
static const u32 sDynamaxLevels_Gfx[]               = INCGFX_U32("graphics/summary_screen/swsh/dynamax_levels.png", ".4bpp.smol");
static const u32 sMoveSlot_Gfx[]                    = INCGFX_U32("graphics/summary_screen/swsh/move_slot.png", ".4bpp.smol");
static const u32 sPokerusCuredIcon_Gfx[]            = INCGFX_U32("graphics/summary_screen/swsh/pokerus_cured_icon.png", ".4bpp.smol");
static const u32 sShinyIcon_Gfx[]                   = INCGFX_U32("graphics/summary_screen/swsh/shiny_icon.png", ".4bpp.smol");
// Share sGenderIcons_Pal
static const u32 sGenderIcons_Gfx[]                 = INCGFX_U32("graphics/summary_screen/swsh/gender_icons.png", ".4bpp.smol");
static const u32 sPageArrows_Gfx[]                  = INCGFX_U32("graphics/summary_screen/swsh/page_arrows.png", ".4bpp.smol");
static const u32 sFriendshipIcon_Gfx[]              = INCGFX_U32("graphics/summary_screen/swsh/heart.png", ".4bpp.smol");
static const u32 sGigantamaxIcon_Gfx[]              = INCGFX_U32("graphics/summary_screen/swsh/gigantamax.png", ".4bpp.smol");
static const u32 sContestHearts_Gfx[]               = INCGFX_U32("graphics/summary_screen/swsh/contest_hearts.png", ".4bpp.smol");
static const u16 sMarkings_Pal[]                    = INCGFX_U16("graphics/summary_screen/swsh/markings.pal", ".gbapal");
static const u16 sGenderIcons_Pal[]                 = INCGFX_U16("graphics/summary_screen/swsh/gender_icons.png", ".gbapal");
static const u16 sDynamaxLevels_Pal[]               = INCGFX_U16("graphics/summary_screen/swsh/dynamax_levels.png", ".gbapal");
static const u16 sMoveSlot_Pals[]                   = INCGFX_U16("graphics/summary_screen/swsh/move_slot.png", ".gbapal");
#if SWSH_SUMMARY_SWSH_TYPE_ICONS == TRUE && SWSH_SUMMARY_SWSH_TYPE_ICONS_SV_PAL == TRUE
    static const u16 sMoveTypes_Pal[] = INCGFX_U16("graphics/summary_screen/swsh/tera_types.png", ".gbapal");
#endif


static const struct BgTemplate sBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 28,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
    {
        .bg = 1,
        .charBaseIndex = 2,
        .mapBaseIndex = 29,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0,
    },
    {
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 30,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0,
    },
    {
        .bg = 3,
        .charBaseIndex = 2,
        .mapBaseIndex = 31,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0,
    },
};

static const s8 sMultiBattleOrder[] = {0, 2, 3, 1, 4, 5};

#define PSS_CHAR_BASE_TILES             1024
#define PSS_SHEET_TILES                 384
#define PSS_CHAR_BASE_2_WIN_LIMIT       768 // screenblock 28 starts here in char base 2
#define PSS_WIN_BASE                    1

#define WIN_PROMPT_SWITCH_W             8
#define WIN_PROMPT_SWITCH_H             2
#define WIN_PROMPT_SWITCH_TILES         (WIN_PROMPT_SWITCH_W * WIN_PROMPT_SWITCH_H)
#define WIN_PROMPT_SWITCH_BASE          PSS_WIN_BASE

#define WIN_MOVES_POWER_ACC_W           7
#define WIN_MOVES_POWER_ACC_H           3
#define WIN_MOVES_POWER_ACC_TILES       (WIN_MOVES_POWER_ACC_W * WIN_MOVES_POWER_ACC_H)
#define WIN_MOVES_POWER_ACC_BASE        (WIN_PROMPT_SWITCH_BASE + WIN_PROMPT_SWITCH_TILES)

// BG2 windows, char base 2 after the tile sheet
#define WIN_PORTRAIT_INFO_W             13
#define WIN_PORTRAIT_INFO_H             2
#define WIN_PORTRAIT_INFO_TILES         (WIN_PORTRAIT_INFO_W * WIN_PORTRAIT_INFO_H)
#define WIN_PORTRAIT_INFO_BASE          PSS_SHEET_TILES

#define WIN_PROMPT_W                    14
#define WIN_PROMPT_H                    2
#define WIN_PROMPT_TILES                (WIN_PROMPT_W * WIN_PROMPT_H)
#define WIN_PROMPT_BASE                 (WIN_PORTRAIT_INFO_BASE + WIN_PORTRAIT_INFO_TILES)

#define PSS_PAGE_WIN_BASE               (WIN_MOVES_POWER_ACC_BASE + WIN_MOVES_POWER_ACC_TILES)

#define WIN_MOVE_NAME_CANVAS_W          (MOVE_SLOT_NAME_SPRITES * MOVE_SLOT_SPRITE_TILES_W)
#define WIN_MOVE_PP_CANVAS_W            MOVE_SLOT_SPRITE_TILES_W
#define WIN_MOVE_CANVAS_H               (MAX_MON_MOVES * MOVE_SLOT_SPRITE_TILES_H)

static const struct WindowTemplate sSummaryTemplate[] =
{
    [PSS_LABEL_WINDOW_PROMPT_SWITCH] = {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 13,
        .width = WIN_PROMPT_SWITCH_W,
        .height = WIN_PROMPT_SWITCH_H,
        .paletteNum = 1,
        .baseBlock = WIN_PROMPT_SWITCH_BASE,
    },
    [PSS_LABEL_WINDOW_MOVES_POWER_ACC] = {
        .bg = 0,
        .tilemapLeft = 4,
        .tilemapTop = 17,
        .width = WIN_MOVES_POWER_ACC_W,
        .height = WIN_MOVES_POWER_ACC_H,
        .paletteNum = 1,
        .baseBlock = WIN_MOVES_POWER_ACC_BASE,
    },
    [PSS_LABEL_WINDOW_PORTRAIT_INFO] = {
        .bg = 2,
        .tilemapLeft = 15,
        .tilemapTop = 1,
        .width = WIN_PORTRAIT_INFO_W,
        .height = WIN_PORTRAIT_INFO_H,
        .paletteNum = 1,
        .baseBlock = WIN_PORTRAIT_INFO_BASE,
    },
    [PSS_LABEL_WINDOW_PROMPT] = {
        .bg = 2,
        .tilemapLeft = 16,
        .tilemapTop = 18,
        .width = WIN_PROMPT_W,
        .height = WIN_PROMPT_H,
        .paletteNum = 1,
        .baseBlock = WIN_PROMPT_BASE,
    },
    [PSS_LABEL_WINDOW_END] = DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sMoveNameCanvasTemplate =
{
    .bg = 0,
    .width = WIN_MOVE_NAME_CANVAS_W,
    .height = WIN_MOVE_CANVAS_H,
};

static const struct WindowTemplate sMovePpCanvasTemplate =
{
    .bg = 0,
    .width = WIN_MOVE_PP_CANVAS_W,
    .height = WIN_MOVE_CANVAS_H,
};

#define WIN_INFO_ITEM_W                 18
#define WIN_INFO_ITEM_H                 7
#define WIN_INFO_ITEM_TILES             (WIN_INFO_ITEM_W * WIN_INFO_ITEM_H)
#define WIN_INFO_ITEM_BASE              PSS_PAGE_WIN_BASE

#define WIN_INFO_SPECIES_W              12
#define WIN_INFO_SPECIES_H              9
#define WIN_INFO_SPECIES_TILES          (WIN_INFO_SPECIES_W * WIN_INFO_SPECIES_H)
#define WIN_INFO_SPECIES_BASE           (WIN_INFO_ITEM_BASE + WIN_INFO_ITEM_TILES)

#define PSS_PAGE_INFO_END               (WIN_INFO_SPECIES_BASE + WIN_INFO_SPECIES_TILES)

static const struct WindowTemplate sPageInfoTemplate[] =
{
    [PSS_DATA_WINDOW_INFO_ITEM] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 12,
        .width = WIN_INFO_ITEM_W,
        .height = WIN_INFO_ITEM_H,
        .paletteNum = 1,
        .baseBlock = WIN_INFO_ITEM_BASE,
    },
    [PSS_DATA_WINDOW_INFO_SPECIES] = {
        .bg = 0,
        .tilemapLeft = 7,
        .tilemapTop = 3,
        .width = WIN_INFO_SPECIES_W,
        .height = WIN_INFO_SPECIES_H,
        .paletteNum = 1,
        .baseBlock = WIN_INFO_SPECIES_BASE,
    },
};

#define WIN_SKILLS_STATS_W              18
#define WIN_SKILLS_STATS_H              7
#define WIN_SKILLS_STATS_TILES          (WIN_SKILLS_STATS_W * WIN_SKILLS_STATS_H)
#define WIN_SKILLS_STATS_BASE           PSS_PAGE_WIN_BASE

#define WIN_SKILLS_ABILITY_W            18
#define WIN_SKILLS_ABILITY_H            5
#define WIN_SKILLS_ABILITY_TILES        (WIN_SKILLS_ABILITY_W * WIN_SKILLS_ABILITY_H)
#define WIN_SKILLS_ABILITY_BASE         (WIN_SKILLS_STATS_BASE + WIN_SKILLS_STATS_TILES)

#define PSS_PAGE_SKILLS_END             (WIN_SKILLS_ABILITY_BASE + WIN_SKILLS_ABILITY_TILES)

static const struct WindowTemplate sPageSkillsTemplate[] =
{
    [PSS_DATA_WINDOW_SKILLS_STATS] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 4,
        .width = WIN_SKILLS_STATS_W,
        .height = WIN_SKILLS_STATS_H,
        .paletteNum = 1,
        .baseBlock = WIN_SKILLS_STATS_BASE,
    },
    [PSS_DATA_WINDOW_SKILLS_ABILITY] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL ? 13 : 11,
        .width = WIN_SKILLS_ABILITY_W,
        .height = WIN_SKILLS_ABILITY_H,
        .paletteNum = 1,
        .baseBlock = WIN_SKILLS_ABILITY_BASE,
    },
};

#define WIN_MOVE_DESCRIPTION_W          18
#define WIN_MOVE_DESCRIPTION_H          5
#define WIN_MOVE_DESCRIPTION_TILES      (WIN_MOVE_DESCRIPTION_W * WIN_MOVE_DESCRIPTION_H)
#define WIN_MOVE_DESCRIPTION_BASE       PSS_PAGE_WIN_BASE

#define PSS_PAGE_MOVES_END              (WIN_MOVE_DESCRIPTION_BASE + WIN_MOVE_DESCRIPTION_TILES)

static const struct WindowTemplate sPageMovesTemplate[] = // This is used for both battle and contest moves
{
    [PSS_DATA_WINDOW_MOVE_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 15,
        .width = WIN_MOVE_DESCRIPTION_W,
        .height = WIN_MOVE_DESCRIPTION_H,
        .paletteNum = 1,
        .baseBlock = WIN_MOVE_DESCRIPTION_BASE,
    },
};

#define WIN_MEMO_NOTE_W                 18
#define WIN_MEMO_NOTE_H                 10
#define WIN_MEMO_NOTE_TILES             (WIN_MEMO_NOTE_W * WIN_MEMO_NOTE_H)
#define WIN_MEMO_NOTE_BASE              PSS_PAGE_WIN_BASE

#define WIN_MEMO_EXP_W                  14
#define WIN_MEMO_EXP_H                  4
#define WIN_MEMO_EXP_TILES              (WIN_MEMO_EXP_W * WIN_MEMO_EXP_H)
#define WIN_MEMO_EXP_BASE               (WIN_MEMO_NOTE_BASE + WIN_MEMO_NOTE_TILES)

#define PSS_PAGE_MEMO_END               (WIN_MEMO_EXP_BASE + WIN_MEMO_EXP_TILES)

static const struct WindowTemplate sPageMemoTemplate[] =
{
    [PSS_DATA_WINDOW_MEMO_NOTE] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 4,
        .width = WIN_MEMO_NOTE_W,
        .height = WIN_MEMO_NOTE_H,
        .paletteNum = 1,
        .baseBlock = WIN_MEMO_NOTE_BASE,
    },
    [PSS_DATA_WINDOW_MEMO_EXP] = {
        .bg = 0,
        .tilemapLeft = 6,
        .tilemapTop = 13,
        .width = WIN_MEMO_EXP_W,
        .height = WIN_MEMO_EXP_H,
        .paletteNum = 1,
        .baseBlock = WIN_MEMO_EXP_BASE,
    },
};

STATIC_ASSERT(ARRAY_COUNT(sPageInfoTemplate) <= PSS_DATA_WINDOW_COUNT, PssPageInfoWindowSlots);
STATIC_ASSERT(ARRAY_COUNT(sPageSkillsTemplate) <= PSS_DATA_WINDOW_COUNT, PssPageSkillsWindowSlots);
STATIC_ASSERT(ARRAY_COUNT(sPageMovesTemplate) <= PSS_DATA_WINDOW_COUNT, PssPageMovesWindowSlots);
STATIC_ASSERT(ARRAY_COUNT(sPageMemoTemplate) <= PSS_DATA_WINDOW_COUNT, PssPageMemoWindowSlots);

STATIC_ASSERT(PSS_PAGE_INFO_END <= PSS_CHAR_BASE_TILES, PssPageInfoTilesOverflow);
STATIC_ASSERT(PSS_PAGE_SKILLS_END <= PSS_CHAR_BASE_TILES, PssPageSkillsTilesOverflow);
STATIC_ASSERT(PSS_PAGE_MOVES_END <= PSS_CHAR_BASE_TILES, PssPageMovesTilesOverflow);
STATIC_ASSERT(PSS_PAGE_MEMO_END <= PSS_CHAR_BASE_TILES, PssPageMemoTilesOverflow);
STATIC_ASSERT(WIN_PROMPT_BASE + WIN_PROMPT_TILES <= PSS_CHAR_BASE_2_WIN_LIMIT, PssBg2WindowTilesOverflow);
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
STATIC_ASSERT(PSS_PAGE_INFO_END <= SUMMARY_GRAPH_FILL_TILE
           && PSS_PAGE_SKILLS_END <= SUMMARY_GRAPH_FILL_TILE
           && PSS_PAGE_MOVES_END <= SUMMARY_GRAPH_FILL_TILE
           && PSS_PAGE_MEMO_END <= SUMMARY_GRAPH_FILL_TILE, GraphFillTileInsideBg0Windows);
#endif

enum {
    COLORID_NORMAL,     // most texts
    COLORID_BAR,        // header, bar prompts, Switch prompt
    COLORID_HIGHLIGHT,  // shiny dex number, "HM can't be forgotten"
    COLORID_STAT_UP,    // nature-boosted stat label
    COLORID_STAT_DOWN,  // nature-reduced stat label
};

// bgColor, textColor, shadowColor, BG palette 1
static const u8 sTextColors[][3] =
{
    [COLORID_NORMAL]    = {0, 4, 3},
    [COLORID_BAR]       = {0, 1, 2},
    [COLORID_HIGHLIGHT] = {0, 5, 6},
    [COLORID_STAT_UP]   = {0, 5, 6},
    [COLORID_STAT_DOWN] = {0, 7, 8},
};

#define BAR_FILL           PIXEL_FILL(4)

static const u32 *const sPageBg1Tilemaps[] =
{
    [PSS_PAGE_INFO] = sSummaryPage_Info_Tilemap,
    [PSS_PAGE_SKILLS] = sSummaryPage_Skills_Tilemap,
    [PSS_PAGE_BATTLE_MOVES] = sSummaryPage_BattleMoves_Tilemap,
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    [PSS_PAGE_CONDITIONS] = sSummaryPage_Conditions_Tilemap,
#endif
    [PSS_PAGE_CONTEST_MOVES] = sSummaryPage_ContestMoves_Tilemap,
    [PSS_PAGE_MEMO] = sSummaryPage_Memo_Tilemap,
};

static void (*const sTextPrinterFunctions[])(void) =
{
    [PSS_PAGE_INFO] = PrintInfoPageText,
    [PSS_PAGE_SKILLS] = PrintSkillsPageText,
    [PSS_PAGE_BATTLE_MOVES] = PrintBattleMoves,
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    [PSS_PAGE_CONDITIONS] = PrintConditionsPageText,
#endif
    [PSS_PAGE_CONTEST_MOVES] = PrintContestMovesPageText,
    [PSS_PAGE_MEMO] = PrintMemoPageText,
};

static void (*const sTextPrinterTasks[])(u8 taskId) =
{
    [PSS_PAGE_INFO] = Task_PrintInfoPage,
    [PSS_PAGE_SKILLS] = Task_PrintSkillsPage,
    [PSS_PAGE_BATTLE_MOVES] = Task_PrintBattleMoves,
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    [PSS_PAGE_CONDITIONS] = Task_PrintConditionsPage,
#endif
    [PSS_PAGE_CONTEST_MOVES] = Task_PrintContestMoves,
    [PSS_PAGE_MEMO] = Task_PrintMemoPage,
};

#define TAG_MOVE_TYPES          30002
#define TAG_MON_MARKINGS        30003
#define TAG_SHINY_ICON          30004
#define TAG_POKERUS_CURED_ICON  30005
#define TAG_CATEGORY_ICONS      30006
#define TAG_STAT_GRADES         30007
#define TAG_FRIENDSHIP_ICON     30008
#define TAG_GIGANTAMAX_ICON     30009
#define TAG_TERA_TYPE           30010
#define TAG_MOVE_TYPES_PAL      30011   // 30011-30013, one per slot
#define TAG_GENDER_ICON         30015
#define TAG_HELD_ITEM_ICON      30017
#define TAG_HELD_ITEM_ICON_ALT  30018
#define TAG_DYNAMAX_LEVELS      30021
#define TAG_MOVE_SLOT_MAIN      30022
#define TAG_MOVE_SLOT_FOCUS     30023
#define TAG_MOVE_SLOT_0         30024
#define TAG_MOVE_SLOT_1         30025
#define TAG_MOVE_SLOT_2         30026
#define TAG_MOVE_SLOT_3         30027
#define TAG_MOVE_SLOT_4         30028
#define TAG_MOVE_CURSOR         30029
#define TAG_PAGE_ARROWS         30030
#define TAG_CONTEST_HEARTS      30031
#define TAG_MOVE_ICON_FOCUS_PAL 30032   // used when going between battle and contest moves pages

#define SPRITE_PRIORITY_0               0
#define SUBPRIORITY_MOVE_CATEGORY       0
#define SUBPRIORITY_CONTEST_HEARTS      SUBPRIORITY_MOVE_CATEGORY
#define SUBPRIORITY_CONDITION_SPARKLE   (SUBPRIORITY_MOVE_CATEGORY + 1)
#define SUBPRIORITY_CONDITION_ICON      (SUBPRIORITY_CONDITION_SPARKLE + 1)

#define SPRITE_PRIORITY_1               1
#define SUBPRIORITY_MOVE_CURSOR         0
#define SUBPRIORITY_LIFTED_TYPE_ICON    (SUBPRIORITY_MOVE_CURSOR + 1)
#define SUBPRIORITY_LIFTED_MOVE_SLOT    (SUBPRIORITY_LIFTED_TYPE_ICON + 1)
#define SUBPRIORITY_TYPE_ICON           (SUBPRIORITY_LIFTED_MOVE_SLOT + 1)
#define SUBPRIORITY_TERA_ICON           SUBPRIORITY_TYPE_ICON
#define SUBPRIORITY_MOVE_SLOT           (SUBPRIORITY_TYPE_ICON + 1)
#define SUBPRIORITY_FRIENDSHIP          SUBPRIORITY_MOVE_SLOT
#define SUBPRIORITY_MARKINGS            SUBPRIORITY_MOVE_SLOT
#define SUBPRIORITY_SHINY               SUBPRIORITY_MOVE_SLOT
#define SUBPRIORITY_POKERUS             SUBPRIORITY_MOVE_SLOT
#define SUBPRIORITY_DYNAMAX_LEVEL       SUBPRIORITY_MOVE_SLOT
#define SUBPRIORITY_HELD_ITEM           SUBPRIORITY_MOVE_SLOT
#define SUBPRIORITY_STATUS              (SUBPRIORITY_MOVE_SLOT + 1)
#define SUBPRIORITY_CAUGHT_BALL         SUBPRIORITY_STATUS
#define SUBPRIORITY_GENDER              SUBPRIORITY_STATUS
#define SUBPRIORITY_GIGANTAMAX          SUBPRIORITY_STATUS
#define SUBPRIORITY_PAGE_ARROW          (SUBPRIORITY_STATUS + 1)

#define SPRITE_PRIORITY_2               2
#define SUBPRIORITY_MON                 0

#define MOVE_TYPES_PAL_SLOT     13      // gTypesInfo palettes 13-15
#define MOVE_TYPES_PAL_COUNT    3
#define MOVE_SLOT_FILL_COLOR    14


// ===============================================
// SWSH Custom Category Icons (local to summary screen only)
// ===============================================

static const struct OamData sOamData_CategoryIcons_SwSh =
{
    .size = SPRITE_SIZE(16x16),
    .shape = SPRITE_SHAPE(16x16),
    .priority = SPRITE_PRIORITY_0,
};

static const struct CompressedSpriteSheet sSpriteSheet_CategoryIcons =
{
    .data = gCategoryIconsSwSh_Gfx,
    .size = 16 * 16 * 3/2,
    .tag = TAG_CATEGORY_ICONS,
};

static const union AnimCmd sSpriteAnim_CategoryPhysical_SwSh[] =
{
    ANIMCMD_FRAME(0, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_CategorySpecial_SwSh[] =
{
    ANIMCMD_FRAME(4, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_CategoryStatus_SwSh[] =
{
    ANIMCMD_FRAME(8, 0),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_CategoryIcons_SwSh[] =
{
    [DAMAGE_CATEGORY_PHYSICAL] = sSpriteAnim_CategoryPhysical_SwSh,
    [DAMAGE_CATEGORY_SPECIAL]  = sSpriteAnim_CategorySpecial_SwSh,
    [DAMAGE_CATEGORY_STATUS]   = sSpriteAnim_CategoryStatus_SwSh,
};

static const struct SpriteTemplate sSpriteTemplate_CategoryIcons =
{
    .tileTag = TAG_CATEGORY_ICONS,
    .paletteTag = TAG_SWSH_UI_PAL,
    .oam = &sOamData_CategoryIcons_SwSh,
    .anims = sSpriteAnimTable_CategoryIcons_SwSh,
};

static const struct CompressedSpriteSheet sSpriteSheet_ContestHearts =
{
    .data = sContestHearts_Gfx,
    .size = CONTEST_HEART_FRAMES * CONTEST_HEART_FRAME_TILES * TILE_SIZE_4BPP,
    .tag = TAG_CONTEST_HEARTS,
};

#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
static const struct OamData sOamData_ContestHearts =
{
    .size = SPRITE_SIZE(32x8),
    .shape = SPRITE_SHAPE(32x8),
    .priority = SPRITE_PRIORITY_0,
};

static const union AnimCmd sSpriteAnim_AppealHearts1[] =
{
    ANIMCMD_FRAME(0 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_AppealHearts2[] =
{
    ANIMCMD_FRAME(1 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_AppealHearts3[] =
{
    ANIMCMD_FRAME(2 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_AppealHearts4[] =
{
    ANIMCMD_FRAME(3 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_JamHearts1[] =
{
    ANIMCMD_FRAME(4 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_JamHearts2[] =
{
    ANIMCMD_FRAME(5 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_JamHearts3[] =
{
    ANIMCMD_FRAME(6 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_JamHearts4[] =
{
    ANIMCMD_FRAME(7 * CONTEST_HEART_FRAME_TILES, 0),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_ContestHearts[CONTEST_HEART_FRAMES] =
{
    sSpriteAnim_AppealHearts1,
    sSpriteAnim_AppealHearts2,
    sSpriteAnim_AppealHearts3,
    sSpriteAnim_AppealHearts4,
    sSpriteAnim_JamHearts1,
    sSpriteAnim_JamHearts2,
    sSpriteAnim_JamHearts3,
    sSpriteAnim_JamHearts4,
};

static const struct SpriteTemplate sSpriteTemplate_ContestHearts =
{
    .tileTag = TAG_CONTEST_HEARTS,
    .paletteTag = TAG_DYNAMAX_LEVELS,
    .oam = &sOamData_ContestHearts,
    .anims = sSpriteAnimTable_ContestHearts,
};

#define CONTEST_HEART_APPEAL_X  22
#define CONTEST_HEART_JAM_X     65
#define CONTEST_HEART_Y         145
#endif

enum FriendshipLevels
{
    FRIENDSHIP_LEVEL_0,
    FRIENDSHIP_LEVEL_1,
    FRIENDSHIP_LEVEL_2,
    FRIENDSHIP_LEVEL_3,
    FRIENDSHIP_LEVEL_4,
    FRIENDSHIP_LEVEL_5,
    FRIENDSHIP_LEVEL_MAX,
    FRIENDSHIP_LEVEL_COUNT,
};

// edit these to change what friendship value the heart icon changes at
static const u8 sFriendshipLevelToThreshold[FRIENDSHIP_LEVEL_COUNT] =
{
    [FRIENDSHIP_LEVEL_0]    = 0,
    [FRIENDSHIP_LEVEL_1]    = 44,
    [FRIENDSHIP_LEVEL_2]    = 88,
    [FRIENDSHIP_LEVEL_3]    = 132,
    [FRIENDSHIP_LEVEL_4]    = 176,
    [FRIENDSHIP_LEVEL_5]    = 220,
    [FRIENDSHIP_LEVEL_MAX]  = MAX_FRIENDSHIP,
};

static const struct OamData sOamData_FriendshipIcon =
{
    .size = SPRITE_SIZE(8x8),
    .shape = SPRITE_SHAPE(8x8),
    .priority = SPRITE_PRIORITY_1,
};

static const struct CompressedSpriteSheet sSpriteSheet_FriendshipIcon =
{
    .data = sFriendshipIcon_Gfx,
    .size = FRIENDSHIP_LEVEL_COUNT * (8 * 8),
    .tag = TAG_FRIENDSHIP_ICON,
};

static const union AnimCmd sSpriteAnim_FriendshipIcon0[] = {
    ANIMCMD_FRAME(FRIENDSHIP_LEVEL_0, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_FriendshipIcon1[] = {
    ANIMCMD_FRAME(FRIENDSHIP_LEVEL_1, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_FriendshipIcon2[] = {
    ANIMCMD_FRAME(FRIENDSHIP_LEVEL_2, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_FriendshipIcon3[] = {
    ANIMCMD_FRAME(FRIENDSHIP_LEVEL_3, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_FriendshipIcon4[] = {
    ANIMCMD_FRAME(FRIENDSHIP_LEVEL_4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_FriendshipIcon5[] = {
    ANIMCMD_FRAME(FRIENDSHIP_LEVEL_5, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_FriendshipIconMax[] = {
    ANIMCMD_FRAME(FRIENDSHIP_LEVEL_MAX, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_FriendshipIcon[FRIENDSHIP_LEVEL_COUNT] = {
    [FRIENDSHIP_LEVEL_0]    = sSpriteAnim_FriendshipIcon0,
    [FRIENDSHIP_LEVEL_1]    = sSpriteAnim_FriendshipIcon1,
    [FRIENDSHIP_LEVEL_2]    = sSpriteAnim_FriendshipIcon2,
    [FRIENDSHIP_LEVEL_3]    = sSpriteAnim_FriendshipIcon3,
    [FRIENDSHIP_LEVEL_4]    = sSpriteAnim_FriendshipIcon4,
    [FRIENDSHIP_LEVEL_5]    = sSpriteAnim_FriendshipIcon5,
    [FRIENDSHIP_LEVEL_MAX]  = sSpriteAnim_FriendshipIconMax,
};

static const struct SpriteTemplate sSpriteTemplate_FriendshipIcon =
{
    .tileTag = TAG_FRIENDSHIP_ICON,
    .paletteTag = TAG_GENDER_ICON,
    .oam = &sOamData_FriendshipIcon,
    .anims = sSpriteAnimTable_FriendshipIcon,
};

static const struct OamData sOamData_MoveTypes =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(32x16),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const union AnimCmd sSpriteAnim_TypeNone[] = {
    ANIMCMD_FRAME(TYPE_NONE * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeNormal[] = {
    ANIMCMD_FRAME(TYPE_NORMAL * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeFighting[] = {
    ANIMCMD_FRAME(TYPE_FIGHTING * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeFlying[] = {
    ANIMCMD_FRAME(TYPE_FLYING * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypePoison[] = {
    ANIMCMD_FRAME(TYPE_POISON * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeGround[] = {
    ANIMCMD_FRAME(TYPE_GROUND * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeRock[] = {
    ANIMCMD_FRAME(TYPE_ROCK * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeBug[] = {
    ANIMCMD_FRAME(TYPE_BUG * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeGhost[] = {
    ANIMCMD_FRAME(TYPE_GHOST * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeSteel[] = {
    ANIMCMD_FRAME(TYPE_STEEL * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeMystery[] = {
    ANIMCMD_FRAME(TYPE_MYSTERY * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeFire[] = {
    ANIMCMD_FRAME(TYPE_FIRE * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeWater[] = {
    ANIMCMD_FRAME(TYPE_WATER * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeGrass[] = {
    ANIMCMD_FRAME(TYPE_GRASS * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeElectric[] = {
    ANIMCMD_FRAME(TYPE_ELECTRIC * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypePsychic[] = {
    ANIMCMD_FRAME(TYPE_PSYCHIC * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeIce[] = {
    ANIMCMD_FRAME(TYPE_ICE * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeDragon[] = {
    ANIMCMD_FRAME(TYPE_DRAGON * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeDark[] = {
    ANIMCMD_FRAME(TYPE_DARK * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeFairy[] = {
    ANIMCMD_FRAME(TYPE_FAIRY * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TypeStellar[] = {
    ANIMCMD_FRAME(TYPE_STELLAR * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_CategoryCool[] = {
    ANIMCMD_FRAME((CONTEST_CATEGORY_COOL + NUMBER_OF_MON_TYPES) * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_CategoryBeauty[] = {
    ANIMCMD_FRAME((CONTEST_CATEGORY_BEAUTY + NUMBER_OF_MON_TYPES) * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_CategoryCute[] = {
    ANIMCMD_FRAME((CONTEST_CATEGORY_CUTE + NUMBER_OF_MON_TYPES) * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_CategorySmart[] = {
    ANIMCMD_FRAME((CONTEST_CATEGORY_SMART + NUMBER_OF_MON_TYPES) * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_CategoryTough[] = {
    ANIMCMD_FRAME((CONTEST_CATEGORY_TOUGH + NUMBER_OF_MON_TYPES) * 8, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_MoveTypes[NUMBER_OF_MON_TYPES + CONTEST_CATEGORIES_COUNT] = {
    [TYPE_NONE] = sSpriteAnim_TypeNone,
    [TYPE_NORMAL] = sSpriteAnim_TypeNormal,
    [TYPE_FIGHTING] = sSpriteAnim_TypeFighting,
    [TYPE_FLYING] = sSpriteAnim_TypeFlying,
    [TYPE_POISON] = sSpriteAnim_TypePoison,
    [TYPE_GROUND] = sSpriteAnim_TypeGround,
    [TYPE_ROCK] = sSpriteAnim_TypeRock,
    [TYPE_BUG] = sSpriteAnim_TypeBug,
    [TYPE_GHOST] = sSpriteAnim_TypeGhost,
    [TYPE_STEEL] = sSpriteAnim_TypeSteel,
    [TYPE_MYSTERY] = sSpriteAnim_TypeMystery,
    [TYPE_FIRE] = sSpriteAnim_TypeFire,
    [TYPE_WATER] = sSpriteAnim_TypeWater,
    [TYPE_GRASS] = sSpriteAnim_TypeGrass,
    [TYPE_ELECTRIC] = sSpriteAnim_TypeElectric,
    [TYPE_PSYCHIC] = sSpriteAnim_TypePsychic,
    [TYPE_ICE] = sSpriteAnim_TypeIce,
    [TYPE_DRAGON] = sSpriteAnim_TypeDragon,
    [TYPE_DARK] = sSpriteAnim_TypeDark,
    [TYPE_FAIRY] = sSpriteAnim_TypeFairy,
    [TYPE_STELLAR] = sSpriteAnim_TypeStellar,
    [NUMBER_OF_MON_TYPES + CONTEST_CATEGORY_COOL] = sSpriteAnim_CategoryCool,
    [NUMBER_OF_MON_TYPES + CONTEST_CATEGORY_BEAUTY] = sSpriteAnim_CategoryBeauty,
    [NUMBER_OF_MON_TYPES + CONTEST_CATEGORY_CUTE] = sSpriteAnim_CategoryCute,
    [NUMBER_OF_MON_TYPES + CONTEST_CATEGORY_SMART] = sSpriteAnim_CategorySmart,
    [NUMBER_OF_MON_TYPES + CONTEST_CATEGORY_TOUGH] = sSpriteAnim_CategoryTough,
};

static const struct CompressedSpriteSheet sSpriteSheet_MoveTypes =
{
#if SWSH_SUMMARY_SWSH_TYPE_ICONS == TRUE
    .data = gMoveTypesSwSh_Gfx,
#else
    .data = gMoveTypes_Gfx,
#endif
    .size = (NUMBER_OF_MON_TYPES + CONTEST_CATEGORIES_COUNT) * 0x100,
    .tag = TAG_MOVE_TYPES
};

static const struct SpriteTemplate sSpriteTemplate_MoveTypes =
{
    .tileTag = TAG_MOVE_TYPES,
    .paletteTag = TAG_MOVE_TYPES,
    .oam = &sOamData_MoveTypes,
    .anims = sSpriteAnimTable_MoveTypes,
};

static const union AnimCmd sSpriteAnim_TeraTypeNone[] = {
    ANIMCMD_FRAME(TYPE_NONE * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeNormal[] = {
    ANIMCMD_FRAME(TYPE_NORMAL * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeFighting[] = {
    ANIMCMD_FRAME(TYPE_FIGHTING * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeFlying[] = {
    ANIMCMD_FRAME(TYPE_FLYING * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypePoison[] = {
    ANIMCMD_FRAME(TYPE_POISON * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeGround[] = {
    ANIMCMD_FRAME(TYPE_GROUND * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeRock[] = {
    ANIMCMD_FRAME(TYPE_ROCK * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeBug[] = {
    ANIMCMD_FRAME(TYPE_BUG * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeGhost[] = {
    ANIMCMD_FRAME(TYPE_GHOST * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeSteel[] = {
    ANIMCMD_FRAME(TYPE_STEEL * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeMystery[] = {
    ANIMCMD_FRAME(TYPE_MYSTERY * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeFire[] = {
    ANIMCMD_FRAME(TYPE_FIRE * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeWater[] = {
    ANIMCMD_FRAME(TYPE_WATER * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeGrass[] = {
    ANIMCMD_FRAME(TYPE_GRASS * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeElectric[] = {
    ANIMCMD_FRAME(TYPE_ELECTRIC * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypePsychic[] = {
    ANIMCMD_FRAME(TYPE_PSYCHIC * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeIce[] = {
    ANIMCMD_FRAME(TYPE_ICE * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeDragon[] = {
    ANIMCMD_FRAME(TYPE_DRAGON * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeDark[] = {
    ANIMCMD_FRAME(TYPE_DARK * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeFairy[] = {
    ANIMCMD_FRAME(TYPE_FAIRY * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_TeraTypeStellar[] = {
    ANIMCMD_FRAME(TYPE_STELLAR * 4, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_TeraType[NUMBER_OF_MON_TYPES] = {
    [TYPE_NONE] = sSpriteAnim_TeraTypeNone,
    [TYPE_NORMAL] = sSpriteAnim_TeraTypeNormal,
    [TYPE_FIGHTING] = sSpriteAnim_TeraTypeFighting,
    [TYPE_FLYING] = sSpriteAnim_TeraTypeFlying,
    [TYPE_POISON] = sSpriteAnim_TeraTypePoison,
    [TYPE_GROUND] = sSpriteAnim_TeraTypeGround,
    [TYPE_ROCK] = sSpriteAnim_TeraTypeRock,
    [TYPE_BUG] = sSpriteAnim_TeraTypeBug,
    [TYPE_GHOST] = sSpriteAnim_TeraTypeGhost,
    [TYPE_STEEL] = sSpriteAnim_TeraTypeSteel,
    [TYPE_MYSTERY] = sSpriteAnim_TeraTypeMystery,
    [TYPE_FIRE] = sSpriteAnim_TeraTypeFire,
    [TYPE_WATER] = sSpriteAnim_TeraTypeWater,
    [TYPE_GRASS] = sSpriteAnim_TeraTypeGrass,
    [TYPE_ELECTRIC] = sSpriteAnim_TeraTypeElectric,
    [TYPE_PSYCHIC] = sSpriteAnim_TeraTypePsychic,
    [TYPE_ICE] = sSpriteAnim_TeraTypeIce,
    [TYPE_DRAGON] = sSpriteAnim_TeraTypeDragon,
    [TYPE_DARK] = sSpriteAnim_TeraTypeDark,
    [TYPE_FAIRY] = sSpriteAnim_TeraTypeFairy,
    [TYPE_STELLAR] = sSpriteAnim_TeraTypeStellar
};

static const struct OamData sOamData_TeraType =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(16x16),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct CompressedSpriteSheet sSpriteSheet_TeraType =
{
    .data = sTeraTypes_Gfx,
    .size = NUMBER_OF_MON_TYPES * (16 * 16),
    .tag = TAG_TERA_TYPE
};

static const struct SpriteTemplate sSpriteTemplate_TeraType =
{
    .tileTag = TAG_TERA_TYPE,
    .paletteTag = TAG_TERA_TYPE,
    .oam = &sOamData_TeraType,
    .anims = sSpriteAnimTable_TeraType,
};

static const struct OamData sOamData_MoveSlot =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(32x16),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const union AnimCmd sSpriteAnim_MoveSlot_0[] = {
    ANIMCMD_FRAME(0, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_MoveSlot_1[] = {
    ANIMCMD_FRAME(8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_MoveSlot_2[] = {
    ANIMCMD_FRAME(16, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_MoveSlot_3[] = {
    ANIMCMD_FRAME(24, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_MoveSlot_4[] = {
    ANIMCMD_FRAME(32, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_MoveSlot[] = {
    sSpriteAnim_MoveSlot_0,
    sSpriteAnim_MoveSlot_1,
    sSpriteAnim_MoveSlot_2,
    sSpriteAnim_MoveSlot_3,
    sSpriteAnim_MoveSlot_4,
};

static const u8 sMoveSlotAnims[MOVE_SLOT_SPRITES_COUNT] = {0, 1, 2, 3, 4};

#define MOVE_SLOT_GFX_SIZE ((32 * 16 * 5) / 2)

static const struct CompressedSpriteSheet sSpriteSheets_MoveSlot[MOVE_SLOT_COUNT] =
{
    { .data = sMoveSlot_Gfx, .size = MOVE_SLOT_GFX_SIZE, .tag = TAG_MOVE_SLOT_0 },
    { .data = sMoveSlot_Gfx, .size = MOVE_SLOT_GFX_SIZE, .tag = TAG_MOVE_SLOT_1 },
    { .data = sMoveSlot_Gfx, .size = MOVE_SLOT_GFX_SIZE, .tag = TAG_MOVE_SLOT_2 },
    { .data = sMoveSlot_Gfx, .size = MOVE_SLOT_GFX_SIZE, .tag = TAG_MOVE_SLOT_3 },
    { .data = sMoveSlot_Gfx, .size = MOVE_SLOT_GFX_SIZE, .tag = TAG_MOVE_SLOT_4 },
};

static const struct SpritePalette sSpritePal_MoveSlotMain  = {
    .data = sMoveSlot_Pals,
    .tag = TAG_MOVE_SLOT_MAIN
};

static const struct SpritePalette sSpritePal_MoveSlotFocus = {
    .data = &sMoveSlot_Pals[16],
    .tag = TAG_MOVE_SLOT_FOCUS
};

static const u16 sMoveSlotTileTags[MOVE_SLOT_COUNT] =
{
    TAG_MOVE_SLOT_0, TAG_MOVE_SLOT_1, TAG_MOVE_SLOT_2, TAG_MOVE_SLOT_3, TAG_MOVE_SLOT_4
};

static const struct SpriteTemplate sMoveSlotSpriteTemplates[MOVE_SLOT_COUNT] =
{
    { .tileTag = TAG_MOVE_SLOT_0, .paletteTag = TAG_MOVE_SLOT_MAIN, .oam = &sOamData_MoveSlot, .anims = sSpriteAnimTable_MoveSlot },
    { .tileTag = TAG_MOVE_SLOT_1, .paletteTag = TAG_MOVE_SLOT_MAIN, .oam = &sOamData_MoveSlot, .anims = sSpriteAnimTable_MoveSlot },
    { .tileTag = TAG_MOVE_SLOT_2, .paletteTag = TAG_MOVE_SLOT_MAIN, .oam = &sOamData_MoveSlot, .anims = sSpriteAnimTable_MoveSlot },
    { .tileTag = TAG_MOVE_SLOT_3, .paletteTag = TAG_MOVE_SLOT_MAIN, .oam = &sOamData_MoveSlot, .anims = sSpriteAnimTable_MoveSlot },
    { .tileTag = TAG_MOVE_SLOT_4, .paletteTag = TAG_MOVE_SLOT_MAIN, .oam = &sOamData_MoveSlot, .anims = sSpriteAnimTable_MoveSlot },
};

enum {
    MOVE_SLOT_COLORID_NAME,
    MOVE_SLOT_COLORID_PP_HALF,  // PP entries order follows GetCurrentPPToMaxPPState
    MOVE_SLOT_COLORID_PP_LOW,
    MOVE_SLOT_COLORID_PP_EMPTY,
    MOVE_SLOT_COLORID_PP_FULL,
};

static const union TextColor sMoveSlotTextColors[] =
{
    [MOVE_SLOT_COLORID_NAME]     = { .background = 0, .foreground = 9, .shadow = 10 },
    [MOVE_SLOT_COLORID_PP_HALF]  = { .background = 0, .foreground = 1, .shadow = 2  },
    [MOVE_SLOT_COLORID_PP_LOW]   = { .background = 0, .foreground = 3, .shadow = 4  },
    [MOVE_SLOT_COLORID_PP_EMPTY] = { .background = 0, .foreground = 5, .shadow = 6  },
    [MOVE_SLOT_COLORID_PP_FULL]  = { .background = 0, .foreground = 7, .shadow = 8  },
};
#define MOVE_SLOT_NAME_FILL_COLOR 14
#define MOVE_SLOT_PP_FILL_COLOR   15
#define MOVE_SLOT_NAME_FILL_X     8
#define MOVE_SLOT_NAME_FILL_W     80
#define MOVE_SLOT_NAME_TEXT_X     12
#define MOVE_SLOT_PP_FILL_W       26
#define MOVE_SLOT_PP_TEXT_X       1

static const struct OamData sOamData_Cursor =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = SPRITE_PRIORITY_1,
};

static const struct CompressedSpriteSheet sSpriteSheet_Cursor =
{
    .data = gCursorSwSh_Gfx,
    .size = (16 * 16) / 2,
    .tag = TAG_MOVE_CURSOR
};

static const struct SpriteTemplate sSpriteTemplate_Cursor =
{
    .tileTag = TAG_MOVE_CURSOR,
    .paletteTag = TAG_SWSH_UI_PAL,
    .oam = &sOamData_Cursor,
};

// Shared palette for the Dynamax level and Gigantamax sprites
static const struct SpritePalette sSpritePal_DynamaxLevels =
{
    .data = sDynamaxLevels_Pal,
    .tag = TAG_DYNAMAX_LEVELS,
};


enum DynamaxLevels
{
    DYNAMAX_LEVEL_0,
    DYNAMAX_LEVEL_1,
    DYNAMAX_LEVEL_2,
    DYNAMAX_LEVEL_3,
    DYNAMAX_LEVEL_4,
    DYNAMAX_LEVEL_5,
    DYNAMAX_LEVEL_6,
    DYNAMAX_LEVEL_7,
    DYNAMAX_LEVEL_8,
    DYNAMAX_LEVEL_9,
    DYNAMAX_LEVEL_10,
    DYNAMAX_LEVEL_COUNT
};

static const struct OamData sOamData_DynamaxLevel =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .size = SPRITE_SIZE(16x16),
    .x = 0,
    .matrixNum = 0,
    .shape = SPRITE_SHAPE(16x16),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct CompressedSpriteSheet sSpriteSheet_DynamaxLevels =
{
    .data = sDynamaxLevels_Gfx,
    .size = 11 * (16 * 16) / 2,
    .tag = TAG_DYNAMAX_LEVELS,
};

// Animation commands for each Dynamax level (0-10)
static const union AnimCmd sSpriteAnim_DynamaxLevel0[] = {
    ANIMCMD_FRAME(0, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel1[] = {
    ANIMCMD_FRAME(4, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel2[] = {
    ANIMCMD_FRAME(8, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel3[] = {
    ANIMCMD_FRAME(12, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel4[] = {
    ANIMCMD_FRAME(16, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel5[] = {
    ANIMCMD_FRAME(20, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel6[] = {
    ANIMCMD_FRAME(24, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel7[] = {
    ANIMCMD_FRAME(28, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel8[] = {
    ANIMCMD_FRAME(32, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel9[] = {
    ANIMCMD_FRAME(36, 0, FALSE, FALSE),
    ANIMCMD_END
};
static const union AnimCmd sSpriteAnim_DynamaxLevel10[] = {
    ANIMCMD_FRAME(40, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_DynamaxLevels[] = {
    sSpriteAnim_DynamaxLevel0,
    sSpriteAnim_DynamaxLevel1,
    sSpriteAnim_DynamaxLevel2,
    sSpriteAnim_DynamaxLevel3,
    sSpriteAnim_DynamaxLevel4,
    sSpriteAnim_DynamaxLevel5,
    sSpriteAnim_DynamaxLevel6,
    sSpriteAnim_DynamaxLevel7,
    sSpriteAnim_DynamaxLevel8,
    sSpriteAnim_DynamaxLevel9,
    sSpriteAnim_DynamaxLevel10,
};

static const struct SpriteTemplate sSpriteTemplate_DynamaxLevel =
{
    .tileTag = TAG_DYNAMAX_LEVELS,
    .paletteTag = TAG_DYNAMAX_LEVELS,
    .oam = &sOamData_DynamaxLevel,
    .anims = sSpriteAnimTable_DynamaxLevels,
};

static const struct OamData sOamData_GenderIcons =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(16x16),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const union AnimCmd sSpriteAnim_Female[] = {
    ANIMCMD_FRAME(0, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_Male[] = {
    ANIMCMD_FRAME(4, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_GenderIcons[] = {
    sSpriteAnim_Female,
    sSpriteAnim_Male,
};

static const struct CompressedSpriteSheet sSpriteSheet_GenderIcons =
{
    .data = sGenderIcons_Gfx,
    .size = 0x200,
    .tag = TAG_GENDER_ICON
};

static const struct SpritePalette sSpritePal_GenderIcons =
{
    .data = sGenderIcons_Pal,
    .tag = TAG_GENDER_ICON
};

static const struct SpriteTemplate sSpriteTemplate_GenderIcons =
{
    .tileTag = TAG_GENDER_ICON,
    .paletteTag = TAG_GENDER_ICON,
    .oam = &sOamData_GenderIcons,
    .anims = sSpriteAnimTable_GenderIcons,
};

static const struct OamData sOamData_PageArrows =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x16),
    .size = SPRITE_SIZE(8x16),
    .priority = SPRITE_PRIORITY_1,
};

static const union AnimCmd sSpriteAnim_PageArrow_Left[] = {
    ANIMCMD_FRAME(0, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_PageArrow_Right[] = {
    ANIMCMD_FRAME(2, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_PageArrows[] = {
    sSpriteAnim_PageArrow_Left,
    sSpriteAnim_PageArrow_Right,
};

static const struct CompressedSpriteSheet sSpriteSheet_PageArrows =
{
    .data = sPageArrows_Gfx,
    .size = PAGE_ARROW_FRAMES * PAGE_ARROW_FRAME_TILES * TILE_SIZE_4BPP,
    .tag = TAG_PAGE_ARROWS,
};

// Share sGenderIcons_Pal
static const struct SpriteTemplate sSpriteTemplate_PageArrows =
{
    .tileTag = TAG_PAGE_ARROWS,
    .paletteTag = TAG_GENDER_ICON,
    .oam = &sOamData_PageArrows,
    .anims = sSpriteAnimTable_PageArrows,
    .callback = SpriteCB_PageArrow,
};

static const struct OamData sOamData_ShinyIcon =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct CompressedSpriteSheet sSpriteSheet_ShinyIcon =
{
    .data = sShinyIcon_Gfx,
    .size = 8*8/2,
    .tag = TAG_SHINY_ICON
};

static const struct SpriteTemplate sSpriteTemplate_ShinyIcon =
{
    .tileTag = TAG_SHINY_ICON,
    .paletteTag = TAG_GENDER_ICON,
    .oam = &sOamData_ShinyIcon,
};

static const struct OamData sOamData_GigantamaxIcon =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(16x16),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct CompressedSpriteSheet sSpriteSheet_GigantamaxIcon =
{
    .data = sGigantamaxIcon_Gfx,
    .size = (16*16)/2,
    .tag = TAG_GIGANTAMAX_ICON
};

static const struct SpriteTemplate sSpriteTemplate_GigantamaxIcon =
{
    .tileTag = TAG_GIGANTAMAX_ICON,
    .paletteTag = TAG_DYNAMAX_LEVELS,
    .oam = &sOamData_GigantamaxIcon,
};

static const struct OamData sOamData_PokerusCuredIcon =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 0,
    .priority = SPRITE_PRIORITY_1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct CompressedSpriteSheet sSpriteSheet_PokerusCuredIcon =
{
    .data = sPokerusCuredIcon_Gfx,
    .size = 8*8,
    .tag = TAG_POKERUS_CURED_ICON
};

static const struct SpriteTemplate sSpriteTemplate_PokerusCuredIcon =
{
    .tileTag = TAG_POKERUS_CURED_ICON,
    .paletteTag = TAG_GENDER_ICON,
    .oam = &sOamData_PokerusCuredIcon,
};

#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
static const struct OamData sOam_SheenSparkle =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = SPRITE_PRIORITY_0,
};

static const union AnimCmd sAnim_SheenSparkle[] =
{
    ANIMCMD_FRAME( 0, 5),
    ANIMCMD_FRAME( 4, 5),
    ANIMCMD_FRAME( 8, 5),
    ANIMCMD_FRAME(12, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(20, 5),
    ANIMCMD_FRAME(24, 5),
    ANIMCMD_END
};

static const union AnimCmd *const sAnims_SheenSparkle[] =
{
    sAnim_SheenSparkle,
};

static const struct SpriteTemplate sSpriteTemplate_SheenSparkle =
{
    .tileTag    = TAG_CONDITION_SPARKLE,
    .paletteTag = TAG_GENDER_ICON,
    .oam        = &sOam_SheenSparkle,
    .anims      = sAnims_SheenSparkle,
    .callback   = SpriteCB_SheenSparkle,
};

static const struct SpriteTemplate sSpriteTemplate_MaxCondSparkle =
{
    .tileTag    = TAG_CONDITION_SPARKLE,
    .paletteTag = TAG_GENDER_ICON,
    .oam        = &sOam_SheenSparkle,
    .anims      = sAnims_SheenSparkle,
    .callback   = SpriteCB_MaxCondSparkle,
};
#endif

// code
void ShowPokemonSummaryScreen_SwSh(u8 mode, void *mons, u8 monIndex, u8 maxMonIndex, void (*callback)(void))
{
    u8 pageCount = PSS_PAGE_COUNT;

    sMonSummaryScreen = AllocZeroed(sizeof(*sMonSummaryScreen));
    sMonSummaryScreen->mode = mode;
    sMonSummaryScreen->heldMoveSlot = MOVE_SLOT_COUNT;
    sMonSummaryScreen->heldMoveSlotAnimId = INVALID_COMFY_ANIM;
    sMonSummaryScreen->cursorAnimId = INVALID_COMFY_ANIM;
    sMonSummaryScreen->cursorBobAnimId = INVALID_COMFY_ANIM;
    sMonSummaryScreen->pageArrowAnimIds[0] = INVALID_COMFY_ANIM;
    sMonSummaryScreen->pageArrowAnimIds[1] = INVALID_COMFY_ANIM;
    if (monIndex == PC_MON_CHOSEN)
    {
        sMonSummaryScreen->monList.boxMons = GetBoxedMonPtr(gSpecialVar_MonBoxId, 0);
        sMonSummaryScreen->curMonIndex = gSpecialVar_MonBoxPos;
        sMonSummaryScreen->maxMonIndex = IN_BOX_COUNT - 1;
    }
    else
    {
        sMonSummaryScreen->monList.mons = mons;
        sMonSummaryScreen->curMonIndex = monIndex;
        sMonSummaryScreen->maxMonIndex = maxMonIndex;
    }
    sMonSummaryScreen->callback = callback;
    if (gInitialSummaryScreenCallback == NULL)
        gInitialSummaryScreenCallback = callback;

    if (mode == SUMMARY_MODE_BOX || monIndex == PC_MON_CHOSEN)
        sMonSummaryScreen->isBoxMon = TRUE;
    else
        sMonSummaryScreen->isBoxMon = FALSE;

    switch (mode)
    {
    case SUMMARY_MODE_NORMAL:
    case SUMMARY_MODE_BOX:
    case SUMMARY_MODE_BOX_CURSOR:
    case SUMMARY_MODE_RELEARNER_BATTLE:
    case SUMMARY_MODE_RELEARNER_CONTEST:
        sMonSummaryScreen->minPageIndex = 0;
        sMonSummaryScreen->maxPageIndex = pageCount - 1;
        break;
    case SUMMARY_MODE_LOCK_MOVES:
        sMonSummaryScreen->minPageIndex = 0;
        sMonSummaryScreen->maxPageIndex = pageCount - 1;
        sMonSummaryScreen->lockMovesFlag = TRUE;
        break;
    case SUMMARY_MODE_BXPY:
        sMonSummaryScreen->minPageIndex = PSS_PAGE_INFO;
        sMonSummaryScreen->maxPageIndex = PSS_PAGE_BATTLE_MOVES;
        sMonSummaryScreen->lockMovesFlag = TRUE;
        break;
    case SUMMARY_MODE_SELECT_MOVE:
        sMonSummaryScreen->minPageIndex = PSS_PAGE_BATTLE_MOVES;
        sMonSummaryScreen->maxPageIndex = PSS_PAGE_CONTEST_MOVES;
        sMonSummaryScreen->lockMonFlag = TRUE;
        sMonSummaryScreen->moveInfoShown = TRUE;
        break;
    }

    if (mode == SUMMARY_MODE_RELEARNER_BATTLE)
        sMonSummaryScreen->currPageIndex = PSS_PAGE_BATTLE_MOVES;
    else if (mode == SUMMARY_MODE_RELEARNER_CONTEST)
        sMonSummaryScreen->currPageIndex = PSS_PAGE_CONTEST_MOVES;
    else if (mode == SUMMARY_MODE_SELECT_MOVE
            && gRelearnMode == RELEARN_MODE_PSS_PAGE_CONTEST_MOVES)
        sMonSummaryScreen->currPageIndex = PSS_PAGE_CONTEST_MOVES;
    else
        sMonSummaryScreen->currPageIndex = sMonSummaryScreen->minPageIndex;

    SummaryScreen_SetAnimDelayTaskId_SwSh(TASK_NONE);
    StopPokemonAnimationDelayTask();

    if (gMonSpritesGfxPtr == NULL)
        CreateMonSpritesGfxManager(MON_SPR_GFX_MANAGER_A, MON_SPR_GFX_MODE_NORMAL);

    if (mode != SUMMARY_MODE_SELECT_MOVE && mode != SUMMARY_MODE_RELEARNER_BATTLE && mode != SUMMARY_MODE_RELEARNER_CONTEST)
        gMoveRelearnerState = MOVE_RELEARNER_LEVEL_UP_MOVES;

    SetMainCallback2(CB2_InitSummaryScreen);
}

void ShowSelectMovePokemonSummaryScreen_SwSh(struct Pokemon *mons, u8 monIndex, void (*callback)(void), u16 newMove)
{
    ShowPokemonSummaryScreen_SwSh(SUMMARY_MODE_SELECT_MOVE, mons, monIndex, gPartiesCount[B_TRAINER_PLAYER] - 1, callback);
    sMonSummaryScreen->newMove = newMove;
}

static void MainCB2(void)
{
#if SWSH_SUMMARY_STATUS_ICON_FADE
    UpdateStatusIconFade();
#endif
    AdvanceComfyAnimations();
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void VBlank(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    ScanlineEffect_InitHBlankDmaTransfer();
    if (SWSH_SUMMARY_SCROLLING_BG)
    {
        ChangeBgX(3, 64, BG_COORD_ADD);
        ChangeBgY(3, 64, BG_COORD_ADD);
    }
    if (SWSH_SUMMARY_MON_IDLE_ANIMS && !sMonSummaryScreen->summary.isEgg)
    {
        RunMonAnimTimer();
    }
}

// Mon sprite data fields
#define sSpecies data[0]
#define sDontFlip data[1]
#define sDelayAnim data[2]

static void RunMonAnimTimer(void)
{
    u32 i;

    if (gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].callback == SpriteCallbackDummy) // mon anim is finished
    {
        sMonSummaryScreen->monAnimTimer++;
    }

    if (sMonSummaryScreen->monAnimTimer > SWSH_SUMMARY_MON_IDLE_ANIMS_FRAMES
        && sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON] != SPRITE_NONE) // time to re-run the anim
    {
        for (i = 1; i < 8; i++)
            gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].data[i] = 0; // sprite data isn't always cleared after the anim finishes

        gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].sSpecies = BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, sMonSummaryScreen->summary.species2);
        gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].callback = SpriteCB_Pokemon;

        sMonSummaryScreen->monAnimTimer = 0;
    }
}

static void CB2_InitSummaryScreen(void)
{
    while (MenuHelpers_ShouldWaitForLinkRecv() != TRUE && LoadGraphics() != TRUE && MenuHelpers_IsLinkActive() != TRUE);
}

static bool8 LoadGraphics(void)
{
    switch (gMain.state)
    {
    case 0:
        SetVBlankHBlankCallbacksToNull();
        ResetVramOamAndBgCntRegs();
        ClearScheduledBgCopiesToVram();
        gMain.state++;
        break;
    case 1:
        ScanlineEffect_Stop();
        gMain.state++;
        break;
    case 2:
        ResetPaletteFade();
        gPaletteFade.bufferTransferDisabled = 1;
        gMain.state++;
        break;
    case 3:
        ResetSpriteData();
        gMain.state++;
        break;
    case 4:
        FreeAllSpritePalettes();
        gMain.state++;
        break;
    case 5:
        InitBGs();
        sMonSummaryScreen->switchCounter = 0;
        gMain.state++;
        break;
    case 6:
        if (DecompressGraphics() != FALSE)
            gMain.state++;
        break;
    case 7:
        ResetWindows();
        gMain.state++;
        break;
    case 8:
        CopyMonToSummaryStruct(&sMonSummaryScreen->currentMon);
        gMain.state++;
        break;
    case 9:
        ExtractMonDataToSummaryStruct(&sMonSummaryScreen->currentMon);
        gMain.state++;
        break;
    case 10:
        PrintMonPortraitInfo();
        gMain.state++;
        break;
    case 11:
        PrintPagePrompts();
        gMain.state++;
        break;
    case 12:
        ResetSpriteIds();
        PrintPageSpecificText(sMonSummaryScreen->currPageIndex);
        gMain.state++;
        break;
    case 13:
        DrawPageIndicator(sMonSummaryScreen->currPageIndex);
        gMain.state++;
        break;
    case 14:
        PutPageWindowTilemaps(sMonSummaryScreen->currPageIndex);
        gMain.state++;
        break;
    case 15:
        CreateMoveTypeIcons();
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE && SWSH_SUMMARY_CATEGORY_ICONS
            && sMonSummaryScreen->currPageIndex != PSS_PAGE_CONTEST_MOVES
        )
            ShowCategoryIcon(sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex]);
        sMonSummaryScreen->switchCounter = 0;
        gMain.state++;
        break;
    case 16:
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON] = LoadMonGfxAndSprite(&sMonSummaryScreen->currentMon, &sMonSummaryScreen->switchCounter);

        if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON] != SPRITE_NONE)
        {
            if (SWSH_SUMMARY_MON_SHADOWS)
            {
                sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_SHADOW] = CreateMonShadowSprite(sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON], FALSE);
            }
            sMonSummaryScreen->monAnimTimer = 0;
            sMonSummaryScreen->monAnimPlayed = FALSE;
            sMonSummaryScreen->switchCounter = 0;
            gMain.state++;
        }
        break;
    case 17:
        CreateMonMarkingsSprite(&sMonSummaryScreen->currentMon);
        gMain.state++;
        break;
    case 18:
        CreateCaughtBallSprite(&sMonSummaryScreen->currentMon);
        gMain.state++;
        break;
    case 19:
        CreateStatusSprite();
        gMain.state++;
        break;
    case 20:
        CreateGenderSprite(&sMonSummaryScreen->currentMon, sMonSummaryScreen->summary.species);
        gMain.state++;
        break;
    case 21:
        if(SWSH_SUMMARY_SHOW_GIGANTAMAX)
            CreateGigantamaxSprite();
        gMain.state++;
        break;
    case 22:
        CreatePageArrows();
        UpdatePageArrowVisibility();
        gMain.state++;
        break;
    case 23:
        SetTypeIcons();
        if (sMonSummaryScreen->currPageIndex == PSS_PAGE_INFO)
        {
            RefreshInfoPageItemTilemap();
        }
        TrySetInfoPageIcons();
        if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES
            || sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
            CreateMoveSlotSprites();
        else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_SKILLS)
            CreateDynamaxLevelSprites();
        gMain.state++;
        break;
    case 24:
        if (sMonSummaryScreen->mode != SUMMARY_MODE_SELECT_MOVE)
            CreateTask(Task_HandleInput, 0);
        else
            CreateTask(Task_SetHandleReplaceMoveInput, 0);
        gMain.state++;
        break;
    case 25:
        BlendPalettes(PALETTES_ALL, 16, 0);
        gMain.state++;
        break;
    case 26:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        gPaletteFade.bufferTransferDisabled = 0;
        gMain.state++;
        break;
    default:
        SetVBlankCallback(VBlank);
        SetMainCallback2(MainCB2);
        return TRUE;
    }
    return FALSE;
}

// status icon fade holds alpha blend reg at rest, transitions take over as needed
static void SetSummaryBlendRegs(void)
{
#if SWSH_SUMMARY_STATUS_ICON_FADE
    SetGpuReg(REG_OFFSET_BLDCNT, PSS_BLDCNT_STATUS);
    ResetStatusIconFade();
#else
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
#endif
}

static void InitBGs(void)
{
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    SetBgTilemapBuffer(3, sMonSummaryScreen->bg3TilemapBuffers);
    SetBgTilemapBuffer(2, sMonSummaryScreen->bg2TilemapBuffer);
    SetBgTilemapBuffer(1, sMonSummaryScreen->bg1TilemapBuffer);
    SetBgTilemapBuffer(0, sMonSummaryScreen->bg0TilemapBuffer);
    ResetAllBgsCoordinates();
    ScheduleBgCopyTilemapToVram(3);
    ScheduleBgCopyTilemapToVram(2);
    ScheduleBgCopyTilemapToVram(1);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetSummaryBlendRegs();
    ShowBg(3);
    ShowBg(2);
    ShowBg(0);
    if (IsBg1Shown(sMonSummaryScreen->currPageIndex))
    {
        ShowBg(1);
    }
}

static bool8 DecompressGraphics(void)
{
    switch (sMonSummaryScreen->switchCounter)
    {
    case 0:
        ResetTempTileDataBuffers();
        DecompressAndCopyTileDataToVram(1, &sSummaryScreen_Gfx, 0, 0, 0);
        sMonSummaryScreen->switchCounter++;
        break;
    case 1:
        if (FreeTempTileDataBuffersIfPossible() != 1)
        {
            DecompressDataWithHeaderWram(sSummaryBg2_Tilemap, sMonSummaryScreen->bg2TilemapBuffer);
            sMonSummaryScreen->switchCounter++;
        }
        break;
    case 2:
        LoadPageBg1Map(sMonSummaryScreen->currPageIndex);
        sMonSummaryScreen->switchCounter++;
        break;
    case 3:
        DecompressDataWithHeaderWram(sSummaryBg3_Tilemap, sMonSummaryScreen->bg3TilemapBuffers);
        sMonSummaryScreen->switchCounter++;
        break;
    case 4:
        LoadPalette(sSummaryScreen_Pal, BG_PLTT_ID(0), sizeof(sSummaryScreen_Pal));
        sMonSummaryScreen->switchCounter++;
        break;
    case 5:
        LoadCompressedSpriteSheet(&sSpriteSheet_MoveTypes);
        sMonSummaryScreen->switchCounter++;
        break;
    case 6:
        LoadCompressedSpriteSheet(&sSpriteSheet_Cursor);
        sMonSummaryScreen->switchCounter++;
        break;
    case 7:
        LoadCompressedSpriteSheet(&gSpriteSheet_StatusIconsSwSh);
        sMonSummaryScreen->switchCounter++;
        break;
    case 8:
        LoadSpritePalette(&gSpritePalette_SwShUI);
        sMonSummaryScreen->switchCounter++;
        break;
    case 9:
        LoadCompressedSpriteSheet(&sSpriteSheet_ShinyIcon);
        sMonSummaryScreen->switchCounter++;
        break;
    case 10:
        LoadCompressedSpriteSheet(&sSpriteSheet_PokerusCuredIcon);
        sMonSummaryScreen->switchCounter++;
        break;
    case 11:
        if (SWSH_SUMMARY_CATEGORY_ICONS)
            LoadCompressedSpriteSheet(&sSpriteSheet_CategoryIcons);
        sMonSummaryScreen->switchCounter++;
        break;
    case 12:
        if (SWSH_SUMMARY_SHOW_FRIENDSHIP)
            LoadCompressedSpriteSheet(&sSpriteSheet_FriendshipIcon);
        sMonSummaryScreen->switchCounter++;
        break;
    case 13:
        LoadSpritePalette(&sSpritePal_GenderIcons);
        sMonSummaryScreen->switchCounter++;
        break;
    case 14:
        LoadCompressedSpriteSheet(&sSpriteSheet_PageArrows);
        sMonSummaryScreen->switchCounter++;
        break;
    case 15:
    {
    #if SWSH_SUMMARY_SWSH_TYPE_ICONS == TRUE && SWSH_SUMMARY_SWSH_TYPE_ICONS_SV_PAL == TRUE
        const u16 *pal = sMoveTypes_Pal;
    #elif SWSH_SUMMARY_SWSH_TYPE_ICONS == TRUE
        const u16 *pal = gMoveTypesSwSh_Pal;
    #else
        const u16 *pal = gMoveTypes_Pal;
    #endif
        u32 i;

        for (i = 0; i < MOVE_TYPES_PAL_COUNT; i++)
        {
            struct SpritePalette spritePal = {&pal[PLTT_ID(i)], TAG_MOVE_TYPES_PAL + i};
            LoadSpritePaletteInSlot(&spritePal, MOVE_TYPES_PAL_SLOT + i);
        }
        sMonSummaryScreen->switchCounter++;
        break;
    }
    case 16:
        if (SWSH_SUMMARY_SHOW_GIGANTAMAX)
            LoadCompressedSpriteSheet(&sSpriteSheet_GigantamaxIcon);
        sMonSummaryScreen->switchCounter++;
        break;
    case 17:
        if (SWSH_SUMMARY_SHOW_TERA_TYPE)
            LoadCompressedSpriteSheet(&sSpriteSheet_TeraType);
        sMonSummaryScreen->switchCounter++;
        break;
    case 18:
        if (SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL)
            LoadCompressedSpriteSheet(&sSpriteSheet_DynamaxLevels);
        sMonSummaryScreen->switchCounter++;
        break;
    case 19:
        if (SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL || SWSH_SUMMARY_SHOW_GIGANTAMAX || SWSH_SUMMARY_SHOW_CONTEST_PAGES)
            LoadSpritePalette(&sSpritePal_DynamaxLevels);
        sMonSummaryScreen->switchCounter++;
        break;
    case 20:
        if (SWSH_SUMMARY_SHOW_CONTEST_PAGES)
            LoadCompressedSpriteSheet(&sSpriteSheet_ContestHearts);
        sMonSummaryScreen->switchCounter++;
        break;
    case 21:
        LoadCompressedSpriteSheet(&sSpriteSheets_MoveSlot[0]);
        sMonSummaryScreen->switchCounter++;
        break;
    case 22:
        LoadCompressedSpriteSheet(&sSpriteSheets_MoveSlot[1]);
        sMonSummaryScreen->switchCounter++;
        break;
    case 23:
        LoadCompressedSpriteSheet(&sSpriteSheets_MoveSlot[2]);
        sMonSummaryScreen->switchCounter++;
        break;
    case 24:
        LoadCompressedSpriteSheet(&sSpriteSheets_MoveSlot[3]);
        sMonSummaryScreen->switchCounter++;
        break;
    case 25:
        LoadCompressedSpriteSheet(&sSpriteSheets_MoveSlot[4]);
        sMonSummaryScreen->switchCounter++;
        break;
    case 26:
        LoadSpritePalette(&sSpritePal_MoveSlotMain);
        sMonSummaryScreen->switchCounter++;
        break;
    case 27:
        LoadSpritePalette(&sSpritePal_MoveSlotFocus);
        sMonSummaryScreen->switchCounter++;
        break;
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    case 28:
        ConditionGraph_Init(&sMonSummaryScreen->conditionGraph);
        CpuFill32(SUMMARY_GRAPH_FILL_PIXELS, (void *)(BG_CHAR_ADDR(0) + SUMMARY_GRAPH_FILL_TILE * TILE_SIZE_4BPP), TILE_SIZE_4BPP);
        sMonSummaryScreen->switchCounter = 0;
        return TRUE;
#else
    case 28:
        sMonSummaryScreen->switchCounter = 0;
        return TRUE;
#endif
    }
    return FALSE;
}

static void CopyMonToSummaryStruct(struct Pokemon *mon)
{
    if (!sMonSummaryScreen->isBoxMon)
    {
        struct Pokemon *partyMon = sMonSummaryScreen->monList.mons;
        *mon = partyMon[sMonSummaryScreen->curMonIndex];
    }
    else
    {
        struct BoxPokemon *boxMon = sMonSummaryScreen->monList.boxMons;
        BoxMonToMon(&boxMon[sMonSummaryScreen->curMonIndex], mon);
    }
}

static void ExtractMonDataToSummaryStruct(struct Pokemon *mon)
{
    u32 i;
    struct PokeSummary *sum = &sMonSummaryScreen->summary;

    sum->species = GetMonData(mon, MON_DATA_SPECIES);
    sum->species2 = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
    sum->exp = GetMonData(mon, MON_DATA_EXP);
    sum->level = GetMonData(mon, MON_DATA_LEVEL);
    sum->abilityNum = GetMonData(mon, MON_DATA_ABILITY_NUM);
    sum->item = GetMonData(mon, MON_DATA_HELD_ITEM);
    sum->pid = GetMonData(mon, MON_DATA_PERSONALITY);
    sum->sanity = GetMonData(mon, MON_DATA_SANITY_IS_BAD_EGG);

    if (sum->sanity)
    {
        sum->isEgg = TRUE;
    }
    else
    {
        sum->isEgg = GetMonData(mon, MON_DATA_IS_EGG);
    }

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        sum->moves[i] = GetMonData(mon, MON_DATA_MOVE1+i);
        sum->pp[i] = GetMonData(mon, MON_DATA_PP1+i);
    }
    sum->ppBonuses = GetMonData(mon, MON_DATA_PP_BONUSES);

    sum->nature = GetNature(mon);
    sum->mintNature = GetMonData(mon, MON_DATA_HIDDEN_NATURE);
    sum->currentHP = GetMonData(mon, MON_DATA_HP);
    sum->maxHP = GetMonData(mon, MON_DATA_MAX_HP);
    sum->atk = GetMonData(mon, MON_DATA_ATK);
    sum->def = GetMonData(mon, MON_DATA_DEF);
    sum->spatk = GetMonData(mon, MON_DATA_SPATK);
    sum->spdef = GetMonData(mon, MON_DATA_SPDEF);
    sum->speed = GetMonData(mon, MON_DATA_SPEED);

    GetMonData(mon, MON_DATA_OT_NAME, sum->OTName);
    ConvertInternationalString(sum->OTName, GetMonData(mon, MON_DATA_LANGUAGE));
    sum->ailment = GetMonAilment(mon);
    sum->OTGender = GetMonData(mon, MON_DATA_OT_GENDER);
    sum->OTID = GetMonData(mon, MON_DATA_OT_ID);
    sum->metLocation = GetMonData(mon, MON_DATA_MET_LOCATION);
    sum->metLevel = GetMonData(mon, MON_DATA_MET_LEVEL);
    sum->metGame = GetMonData(mon, MON_DATA_MET_GAME);
    sum->friendship = GetMonData(mon, MON_DATA_FRIENDSHIP);

    sum->ivHp = GetMonData(mon, MON_DATA_HP_IV);
    sum->ivAtk = GetMonData(mon, MON_DATA_ATK_IV);
    sum->ivDef = GetMonData(mon, MON_DATA_DEF_IV);
    sum->ivSpatk = GetMonData(mon, MON_DATA_SPATK_IV);
    sum->ivSpdef = GetMonData(mon, MON_DATA_SPDEF_IV);
    sum->ivSpeed = GetMonData(mon, MON_DATA_SPEED_IV);

    sum->evHp = GetMonData(mon, MON_DATA_HP_EV);
    sum->evAtk = GetMonData(mon, MON_DATA_ATK_EV);
    sum->evDef = GetMonData(mon, MON_DATA_DEF_EV);
    sum->evSpatk = GetMonData(mon, MON_DATA_SPATK_EV);
    sum->evSpdef = GetMonData(mon, MON_DATA_SPDEF_EV);
    sum->evSpeed = GetMonData(mon, MON_DATA_SPEED_EV);

    sum->ribbonCount = GetMonData(mon, MON_DATA_RIBBON_COUNT);
    sum->teraType = GetMonData(mon, MON_DATA_TERA_TYPE);
    sum->isShiny = GetMonData(mon, MON_DATA_IS_SHINY);
}

// Page indicator icon tile bases (2x2 each; base+0..+3 are TL, TR, BL, BR)
#define PAGE_ICON_TILE_INFO             25
#define PAGE_ICON_TILE_SKILLS           29
#define PAGE_ICON_TILE_BATTLE_MOVES     33
#define PAGE_ICON_TILE_CONDITIONS       37
#define PAGE_ICON_TILE_CONTEST_MOVES    41
#define PAGE_ICON_TILE_MEMO             45
#define PAGE_ICON_TILE_HL_OFFSET        24  // highlighted (active page) tiles are this many tiles before the normal ones

static const u8 sPageIconTiles[] =
{
    [PSS_PAGE_INFO] = PAGE_ICON_TILE_INFO,
    [PSS_PAGE_SKILLS] = PAGE_ICON_TILE_SKILLS,
    [PSS_PAGE_BATTLE_MOVES] = PAGE_ICON_TILE_BATTLE_MOVES,
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    [PSS_PAGE_CONDITIONS] = PAGE_ICON_TILE_CONDITIONS,
#endif
    [PSS_PAGE_CONTEST_MOVES] = PAGE_ICON_TILE_CONTEST_MOVES,
    [PSS_PAGE_MEMO] = PAGE_ICON_TILE_MEMO,
};

static u8 GetRangePages(u8 *pages)
{
    u8 count = 0;
    u8 page;

    for (page = sMonSummaryScreen->minPageIndex; page <= sMonSummaryScreen->maxPageIndex; page++)
    {
        if (SWSH_SUMMARY_SHOW_CONTEST_PAGES || page != PSS_PAGE_CONTEST_MOVES)
        {
            pages[count++] = page;
        }
    }
    return count;
}

static u8 GetIndicatorPages(u8 *pages)
{
    if (sMonSummaryScreen->summary.isEgg)
    {
        pages[0] = PSS_PAGE_INFO;
        return 1;
    }

    return GetRangePages(pages);
}

static void DrawPageIndicator(u8 page)
{
    u8 pages[PSS_PAGE_COUNT] = {0};
    u8 count = GetIndicatorPages(pages);
    u8 slots = min(count, PAGE_INDICATOR_SLOTS);
    u8 pos = 0;
    u8 first, slot;

    while (pages[pos] != page)
        pos++;
    first = (pos > 0) ? pos - 1 : 0;
    first = min(first, count - slots);

    FillBgTilemapBufferRect_Palette0(2, sMonSummaryScreen->bg2TilemapBuffer[PAGE_INDICATOR_ROW * PSS_TILEMAP_SIDE],
                                     PAGE_INDICATOR_FIRST_COL, PAGE_INDICATOR_ROW,
                                     PAGE_INDICATOR_SLOTS * PAGE_INDICATOR_ICON_SIZE, PAGE_INDICATOR_ICON_SIZE);
    for (slot = 0; slot < slots; slot++)
    {
        u8 icon = pages[first + slot];
        u16 tile = sPageIconTiles[icon] - ((icon == page) ? PAGE_ICON_TILE_HL_OFFSET : 0);
        u16 tiles[PAGE_INDICATOR_ICON_SIZE * PAGE_INDICATOR_ICON_SIZE] = { tile, tile + 1, tile + 2, tile + 3 };

        CopyToBgTilemapBufferRect(2, tiles,
                                  PAGE_INDICATOR_FIRST_COL + PAGE_INDICATOR_SLOTS - slots + PAGE_INDICATOR_ICON_SIZE * slot,
                                  PAGE_INDICATOR_ROW, PAGE_INDICATOR_ICON_SIZE, PAGE_INDICATOR_ICON_SIZE);
    }
    SummaryScheduleBgCopy(2);
}

static void CreatePageArrows(void)
{
    u8 pages[PSS_PAGE_COUNT];
    u8 slots = min(GetRangePages(pages), PAGE_INDICATOR_SLOTS);
    s16 inset = PAGE_ARROW_SLOT_WIDTH * (PAGE_INDICATOR_SLOTS - slots);
    u8 i;

    for (i = 0; i < ARRAY_COUNT(sMonSummaryScreen->pageArrowAnimIds); i++)
    {
        s16 x = (i == 0) ? PAGE_ARROW_LEFT_X + inset : PAGE_ARROW_RIGHT_X - inset;
        u8 spriteId = CreateSprite(&sSpriteTemplate_PageArrows, x, PAGE_ARROW_Y, SUBPRIORITY_PAGE_ARROW);

        sMonSummaryScreen->pageArrowAnimIds[i] = CreateComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
            .from = Q_24_8(0),
            .to = Q_24_8(0),
            .durationFrames = 1,
            .easingFunc = ComfyAnimEasing_EaseOutCubic,
        });
        if (sMonSummaryScreen->pageArrowAnimIds[i] == INVALID_COMFY_ANIM)
            gSprites[spriteId].callback = SpriteCallbackDummy;

        StartSpriteAnim(&gSprites[spriteId], i);
        gSprites[spriteId].data[0] = i;
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_ARROW_LEFT + i] = spriteId;
    }
}

static void UpdatePageArrowVisibility(void)
{
    u8 pages[PSS_PAGE_COUNT];
    bool8 hide = GetIndicatorPages(pages) <= 1;
    u8 i;

    for (i = 0; i < ARRAY_COUNT(sMonSummaryScreen->pageArrowAnimIds); i++)
        gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_ARROW_LEFT + i]].invisible = hide;
}

static void SpriteCB_PageArrow(struct Sprite *sprite)
{
    u32 animId = sMonSummaryScreen->pageArrowAnimIds[sprite->data[0]];

    sprite->x2 = ReadComfyAnimValueSmooth(&gComfyAnims[animId]);
}

static void AnimatePageArrow(s8 delta)
{
    u32 animId = sMonSummaryScreen->pageArrowAnimIds[(delta < 0) ? 0 : 1];

    if (animId == INVALID_COMFY_ANIM)
        return;

    InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = Q_24_8((delta < 0) ? -PAGE_ARROW_NUDGE : PAGE_ARROW_NUDGE),
        .to = Q_24_8(0),
        .durationFrames = PAGE_ARROW_NUDGE_FRAMES,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    }, &gComfyAnims[animId]);
}

static void FreeSummaryScreen(void)
{
    ReleaseComfyAnim(sMonSummaryScreen->heldMoveSlotAnimId);
    ReleaseComfyAnim(sMonSummaryScreen->cursorAnimId);
    ReleaseComfyAnim(sMonSummaryScreen->cursorBobAnimId);
    ReleaseComfyAnim(sMonSummaryScreen->pageArrowAnimIds[0]);
    ReleaseComfyAnim(sMonSummaryScreen->pageArrowAnimIds[1]);
    FreeAllWindowBuffers();
    Free(sMonSummaryScreen);
}

static void BeginCloseSummaryScreen(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = CloseSummaryScreen;
}

static void CloseSummaryScreen(u8 taskId)
{
    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE && !gPaletteFade.active)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        for (u32 i = 0; i < ARRAY_COUNT(sTextPrinterTasks); i++)
            DestroyTextPrinterTask(i);
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
        ScanlineEffect_Stop();
#endif
        ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_ALL);
        if (sMonSummaryScreen->callback == gInitialSummaryScreenCallback)
            gInitialSummaryScreenCallback = NULL;
        SetMainCallback2(sMonSummaryScreen->callback);
        gLastViewedMonIndex = sMonSummaryScreen->curMonIndex;
        SummaryScreen_DestroyAnimDelayTask();
        ResetSpriteData();
        FreeAllSpritePalettes();
        StopCryAndClearCrySongs();
        m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, 0x100);
        if (gMonSpritesGfxPtr == NULL)
            DestroyMonSpritesGfxManager(MON_SPR_GFX_MANAGER_A);
        FreeSummaryScreen();
        DestroyTask(taskId);
    }
}

#define tSkillsState data[3]

// Cycle summary page between stats, IVs and EVs
static void ChangeSummaryState(s16 *data, u8 taskId)
{
    switch (tSkillsState)
    {
    case SKILL_STATE_STATS:
        tSkillsState = SKILL_STATE_IVS;
        break;
    case SKILL_STATE_IVS:
        tSkillsState = SKILL_STATE_EVS;
        break;
    case SKILL_STATE_EVS:
        tSkillsState = SKILL_STATE_STATS;
        break;
    }

    gTasks[taskId].func = Task_HandleInput;
}

static void PrintRightAlignedPrompt(u8 windowId, const u8 *text, int maxPx, u8 colorId)
{
    PrintTextOnWindowWithFont(windowId, text, GetStringRightAlignXOffset(FONT_SMALL, text, maxPx), 0, 0, colorId, FONT_SMALL);
}

// draw button prompts when cycling between stats, IVs and EVs
static const u8 *GetSkillsPromptText(u8 mode)
{
    switch (mode)
    {
    case SKILL_STATE_STATS: return COMPOUND_STRING("{A_BUTTON} View IV");
    case SKILL_STATE_IVS:   return COMPOUND_STRING("{A_BUTTON} View EV");
    default:                return COMPOUND_STRING("{A_BUTTON} View Stats");
    }
}

static void DrawNextSkillsButtonPrompt(u8 mode)
{
    PrintBarPrompt(GetSkillsPromptText(mode));
}

#define IS_MOVE_PAGE(page) (page == PSS_PAGE_BATTLE_MOVES || page == PSS_PAGE_CONTEST_MOVES)
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
#define IS_CONDITIONS_PAGE(page) ((page) == PSS_PAGE_CONDITIONS)
#else
#define IS_CONDITIONS_PAGE(page) FALSE
#endif

static void Task_HandleInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 defaultSkillsState = SKILL_STATE_STATS;

    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE && !gPaletteFade.active)
    {
        if (JOY_NEW(DPAD_UP))
        {
            tSkillsState = defaultSkillsState;
            ChangeSummaryPokemon(taskId, -1);
        }
        else if (JOY_NEW(DPAD_DOWN))
        {
            tSkillsState = defaultSkillsState;
            ChangeSummaryPokemon(taskId, 1);
        }
        else if ((JOY_NEW(DPAD_LEFT)))
        {
            tSkillsState = defaultSkillsState;
            ChangePage(taskId, -1);
        }
        else if ((JOY_NEW(DPAD_RIGHT)))
        {
            tSkillsState = defaultSkillsState;
            ChangePage(taskId, 1);
        }
        else if (JOY_NEW(A_BUTTON))
        {
            if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES
                || sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
            {
                PlaySE(SE_SELECT);
                SwitchToMoveSelection(taskId);
            }
            else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_SKILLS)
            {
                if (SWSH_SUMMARY_SHOW_IV_EV)
                {
                    // Cycle through IVs/EVs/stats on pressing A
                    ChangeSummaryState(data, taskId);
                    DrawNextSkillsButtonPrompt(tSkillsState);
                    PlaySE(SE_SELECT);
                    PrintStats(tSkillsState);
                }
            }
        }
        else if (JOY_NEW(B_BUTTON))
        {
            StopPokemonAnimations();
            PlaySE(SE_SELECT);
            VarSet(VAR_BXPY_MON_INDEX, sMonSummaryScreen->curMonIndex);
            BeginCloseSummaryScreen(taskId);
        }
        else if (JOY_NEW(START_BUTTON))
        {
            if (sMonSummaryScreen->currPageIndex == PSS_PAGE_INFO && ShouldShowRename())
            {
                if (sMonSummaryScreen->isBoxMon)
                {
                    gSpecialVar_0x8004 = PC_MON_CHOSEN;
                    gSpecialVar_MonBoxPos = sMonSummaryScreen->curMonIndex;
                    gSpecialVar_MonBoxId = StorageGetCurrentBox();
                }
                else
                {
                    gSpecialVar_0x8004 = sMonSummaryScreen->curMonIndex;
                }
                sMonSummaryScreen->callback = CB2_PssChangePokemonNickname;
                StopPokemonAnimations();
                PlaySE(SE_SELECT);
                BeginCloseSummaryScreen(taskId);
            }
            if (ShouldShowMoveRelearner()
                && (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES
                    || sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES))
            {
                sMonSummaryScreen->callback = CB2_InitLearnMove;
                gRelearnMode = sMonSummaryScreen->currPageIndex;
                gSpecialVar_MonBoxPos = sMonSummaryScreen->curMonIndex;
                if (sMonSummaryScreen->isBoxMon)
                {
                    gSpecialVar_0x8004 = PC_MON_CHOSEN;
                    gSpecialVar_MonBoxPos = sMonSummaryScreen->curMonIndex;
                    gSpecialVar_MonBoxId = StorageGetCurrentBox();
                }
                else
                {
                    gSpecialVar_0x8004 = sMonSummaryScreen->curMonIndex;
                }
                StopPokemonAnimations();
                PlaySE(SE_SELECT);
                BeginCloseSummaryScreen(taskId);
            }
        }
        else if (DEBUG_POKEMON_SPRITE_VISUALIZER && JOY_NEW(SELECT_BUTTON) && !gMain.inBattle)
        {
            sMonSummaryScreen->callback = CB2_Pokemon_Sprite_Visualizer;
            StopPokemonAnimations();
            PlaySE(SE_SELECT);
            CloseSummaryScreen(taskId);
        }
    }
}

#undef tSkillsState

#define tSummaryState data[0]

enum SwitchState
{
    SWITCH_STATE_PREPARE,
    SWITCH_STATE_SWAP,
    SWITCH_STATE_START_ANIM,
    SWITCH_STATE_DONE,
};

static struct BoxPokemon *GetCurrentBoxmon(void)
{
    if (sMonSummaryScreen->isBoxMon)
        return &sMonSummaryScreen->monList.boxMons[sMonSummaryScreen->curMonIndex];
    return &sMonSummaryScreen->monList.mons[sMonSummaryScreen->curMonIndex].box;
}

static bool32 HasAnyRelearnableMoves(enum MoveRelearnerStates state)
{
    return CanBoxMonRelearnMoves(GetCurrentBoxmon(), state);
}

static void UpdateMoveRelearnerState(void)
{
    u32 state;

    sMonSummaryScreen->hasRelearnableMoves = FALSE;
    for (u32 i = 0; i < MOVE_RELEARNER_COUNT; i++)
    {
        state = (gMoveRelearnerState + i) % MOVE_RELEARNER_COUNT;
        if (HasAnyRelearnableMoves(state))
        {
            sMonSummaryScreen->hasRelearnableMoves = TRUE;
            gMoveRelearnerState = state;
            break;
        }
    }
}

static bool32 IsBg1Shown(u8 page)
{
    return !IS_MOVE_PAGE(page) || sMonSummaryScreen->moveInfoShown;
}

static void CopyCompressedTilemapToBg1Rect(const u32 *src, u8 top, u8 height)
{
    void *buf = Alloc(GetDecompressedDataSize(src));

    DecompressDataWithHeaderWram(src, buf);
    CopyToBgTilemapBufferRect(1, buf, 0, top, BOX_WIDTH, height);
    Free(buf);
}

static void LoadPageBg1Map(u8 page)
{
    DecompressDataWithHeaderWram(sPageBg1Tilemaps[page], sMonSummaryScreen->bg1TilemapBuffer);
    if (IS_MOVE_PAGE(page) && (sMonSummaryScreen->lockMovesFlag || sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE))
    {
        FillBgTilemapBufferRect_Palette0(1, 0, SWITCH_CORNER_LEFT, SWITCH_CORNER_TOP, SWITCH_CORNER_WIDTH, SWITCH_CORNER_HEIGHT);
    }
    switch (page)
    {
    case PSS_PAGE_INFO:
        if (sMonSummaryScreen->summary.item != ITEM_NONE || BXPY_SummaryScreen_ItemVisibility(sMonSummaryScreen->mode) == BXPY_ITEM_NO_VISIBILITY)
        {
            CopyCompressedTilemapToBg1Rect(sBoxHeldItem_Tilemap, BOX_HELD_ITEM_TOP, BOX_HELD_ITEM_HEIGHT);
        }
        else
        {
            FillBgTilemapBufferRect_Palette0(1, 0, 0, BOX_HELD_ITEM_TOP, BOX_WIDTH, BOX_HELD_ITEM_HEIGHT);
        }
        break;
    case PSS_PAGE_SKILLS:
#if SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL
        CopyCompressedTilemapToBg1Rect(sBoxDynamax_Tilemap, BOX_ABILITY_TOP, BOX_DYNAMAX_HEIGHT);
        CopyCompressedTilemapToBg1Rect(sBoxAbility_Tilemap, BOX_ABILITY_TOP + BOX_DYNAMAX_HEIGHT, BOX_ABILITY_HEIGHT);
#else
        CopyCompressedTilemapToBg1Rect(sBoxAbility_Tilemap, BOX_ABILITY_TOP, BOX_ABILITY_HEIGHT);
#endif
        break;
    }
    SummaryScheduleBgCopy(1);
}

static void SetFadeBlend(u16 bldcnt, s16 alpha)
{
    SetGpuReg(REG_OFFSET_BLDCNT, bldcnt);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(alpha, PSS_FADE_MAX - alpha));
}

// Returns TRUE once alpha reaches the end of the phase
static bool32 StepFade(u16 bldcnt, s16 *alpha, bool32 fadeIn)
{
    if (fadeIn)
    {
        *alpha += min(PSS_FADE_STEP, PSS_FADE_MAX - *alpha);
    }
    else
    {
        *alpha -= min(PSS_FADE_STEP, *alpha);
    }
    SetFadeBlend(bldcnt, *alpha);
    return *alpha == (fadeIn ? PSS_FADE_MAX : 0);
}

// Mon, shadow, ball, gender, arrows and the move cursor never blend
static void SetPageSpritesBlend(bool32 blend)
{
    u8 mode = blend ? ST_OAM_OBJ_BLEND : ST_OAM_OBJ_NORMAL;
    u8 i;

    for (i = SWSH_SPRITE_ARR_ID_POKERUS_CURED; i < ARRAY_COUNT(sMonSummaryScreen->spriteIds); i++)
    {
        if (i != SWSH_SPRITE_ARR_ID_MOVE_CURSOR && sMonSummaryScreen->spriteIds[i] != SPRITE_NONE)
        {
            gSprites[sMonSummaryScreen->spriteIds[i]].oam.objMode = mode;
        }
    }
    sMonSummaryScreen->markingsSprite->oam.objMode = mode;
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    for (i = 0; i < MAX_CONDITION_SPARKLES; i++)
    {
        if (sMonSummaryScreen->conditionSparkles[i] != NULL)
        {
            sMonSummaryScreen->conditionSparkles[i]->oam.objMode = mode;
        }
    }
#endif
}

#if SWSH_SUMMARY_STATUS_ICON_FADE
static void HoldStatusIcon(void)
{
    struct Sprite *sprite = &gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_STATUS]];

    sprite->oam.objMode = ST_OAM_OBJ_NORMAL;
    if (sMonSummaryScreen->statusFadeLevel > STATUS_ICON_FADE_LEVELS / 2)
    {
        sprite->invisible = TRUE;
    }
}

static void ResumeStatusIconFade(void)
{
    struct Sprite *sprite = &gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_STATUS]];

    sprite->invisible = (GetStatusIcon(&sMonSummaryScreen->currentMon) == STATUS_ICON_NONE);
    if (sMonSummaryScreen->statusFadeSuspended)
    {
        HoldStatusIcon();
        return;
    }
    sprite->oam.objMode = ST_OAM_OBJ_BLEND;
    SetGpuReg(REG_OFFSET_BLDCNT, PSS_BLDCNT_STATUS);
    sMonSummaryScreen->statusFadeAppliedLevel = STATUS_ICON_FADE_LEVELS + 1;
    ApplyStatusIconFadeLevel();
}
#endif

static void BeginTransitionBlend(void)
{
#if SWSH_SUMMARY_STATUS_ICON_FADE
    sMonSummaryScreen->statusFadePaused = TRUE;
    HoldStatusIcon();
#endif
}

static void EndTransitionBlend(void)
{
#if SWSH_SUMMARY_STATUS_ICON_FADE
    sMonSummaryScreen->statusFadePaused = FALSE;
    ResumeStatusIconFade();
#else
    if (!IS_CONDITIONS_PAGE(sMonSummaryScreen->currPageIndex))
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    }
#endif
}

static void ChangeSummaryPokemon(u8 taskId, s8 delta)
{
    s8 monId;

    if (!sMonSummaryScreen->lockMonFlag)
    {
        if (sMonSummaryScreen->isBoxMon == TRUE)
        {
            if (sMonSummaryScreen->currPageIndex != PSS_PAGE_INFO)
            {
                if (delta == 1)
                    delta = 0;
                else
                    delta = 2;
            }
            else
            {
                if (delta == 1)
                    delta = 1;
                else
                    delta = 3;
            }
            monId = AdvanceStorageMonIndex(sMonSummaryScreen->monList.boxMons, sMonSummaryScreen->curMonIndex, sMonSummaryScreen->maxMonIndex, delta);
        }
        else if (IsMultiBattle() && PlayerAndPartnerSharePartyMenu())
        {
            monId = AdvanceMultiBattleMonIndex(delta);
        }
        else
        {
            monId = AdvanceMonIndex(delta);
        }

        if (monId != -1)
        {
            PlaySE(SE_SELECT);
            sMonSummaryScreen->curMonIndex = monId;
            sMonSummaryScreen->monAnimTimer = 0;
            sMonSummaryScreen->monAnimPlayed = FALSE;
            gTasks[taskId].tSummaryState = SWITCH_STATE_PREPARE;
            gTasks[taskId].func = Task_ChangeSummaryMon;
        }
    }
}

struct StatLabelInfo
{
    u8 statIndex;
    const u8 *text;
    u8 x;
    u8 y;
};

static const struct StatLabelInfo sStatLabels[] =
{
    {STAT_HP,     sText_HP_Title,      8,  2},
    {STAT_ATK,    sText_Attack_Title,  80, 2},
    {STAT_DEF,    sText_Defense_Title, 8,  19},
    {STAT_SPATK,  sText_SpAtk_Title,   80, 19},
    {STAT_SPDEF,  sText_SpDef_Title,   8,  36},
    {STAT_SPEED,  sText_Speed_Title,   80, 36},
};

static void PrepareMonSwitch(void)
{
    u8 page = sMonSummaryScreen->currPageIndex;

    sMonSummaryScreen->deferDraw = TRUE;
    sMonSummaryScreen->windowsToCopy = 0;
    sMonSummaryScreen->bgsToCopy = 0;
    sMonSummaryScreen->stagedBallSpriteId = SPRITE_NONE;
    sMonSummaryScreen->stagedItemSpriteId = SPRITE_NONE;
    sMonSummaryScreen->stagedItemRemove = FALSE;
    StopCryAndClearCrySongs();
    SummaryScreen_DestroyAnimDelayTask();
    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].animPaused = TRUE;
    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].callback = SpriteCallbackDummy;
    CopyMonToSummaryStruct(&sMonSummaryScreen->currentMon);
    ExtractMonDataToSummaryStruct(&sMonSummaryScreen->currentMon);
    ClearPageWindowBuffers();

    StageCaughtBallSprite(&sMonSummaryScreen->currentMon);
    PrintMonPortraitInfo();
    DrawPageIndicator(page);
    LoadMonGfx();
    if (IS_MOVE_PAGE(page))
    {
        if (P_SUMMARY_SCREEN_MOVE_RELEARNER)
        {
            gMoveRelearnerState = MOVE_RELEARNER_LEVEL_UP_MOVES;
            UpdateMoveRelearnerState();
        }

        for (u32 i = 0; i < MAX_MON_MOVES; i++)
            StageMoveSlotText(i);
    }
    else
    {
        sTextPrinterFunctions[page]();
    }

    if (page == PSS_PAGE_INFO)
    {
        StageHeldItemSprite();
        RefreshInfoPageItemTilemap();
    }

    PrintPagePrompt(page);
}

static void FlushDeferredDraw(void)
{
    u32 i;

    sMonSummaryScreen->deferDraw = FALSE;
    for (i = 0; i < WINDOWS_MAX; i++)
    {
        if (sMonSummaryScreen->windowsToCopy & (1u << i))
        {
            CopyWindowToVram(i, COPYWIN_GFX);
        }
    }
    for (i = 0; i < NUM_BACKGROUNDS; i++)
    {
        if (sMonSummaryScreen->bgsToCopy & (1u << i))
        {
            ScheduleBgCopyTilemapToVram(i);
        }
    }
    sMonSummaryScreen->windowsToCopy = 0;
    sMonSummaryScreen->bgsToCopy = 0;
}

// all changes of a mon switch show in one VBlank
static void ShowSwitchedMon(void)
{
    u8 page = sMonSummaryScreen->currPageIndex;

    FlushDeferredDraw();
    UpdatePageArrowVisibility();
    UpdateMonMarkingsSprite(&sMonSummaryScreen->currentMon);
    DestroySpriteAndFreeResources(&gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]]);
    if (SWSH_SUMMARY_MON_SHADOWS)
    {
        DestroyMonShadowSprite(sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_SHADOW]);
    }
    LoadMonPaletteAndTemplate();
    sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON] = CreateMonSprite(&sMonSummaryScreen->currentMon);
    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].sDelayAnim = 1;
    if (SWSH_SUMMARY_MON_SHADOWS)
    {
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_SHADOW] = CreateMonShadowSprite(sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON], FALSE);
    }
    SwapCaughtBallSprite();
    CreateGenderSprite(&sMonSummaryScreen->currentMon, sMonSummaryScreen->summary.species);
    if (SWSH_SUMMARY_SHOW_GIGANTAMAX)
    {
        CreateGigantamaxSprite();
    }
    SetTypeIcons();
    HandleStatusSprite(&sMonSummaryScreen->currentMon);

    if (page == PSS_PAGE_INFO)
    {
        SetPokerusCuredSprite();
        SetShinySprite();
        SwapHeldItemSprite();
        if (SWSH_SUMMARY_SHOW_FRIENDSHIP)
        {
            SetFriendshipSprite();
        }
    }
    else if (page == PSS_PAGE_SKILLS)
    {
        CreateDynamaxLevelSprites();
    }
    else if (IS_MOVE_PAGE(page))
    {
        CopyMoveSlotCanvasesToSprites();
    }
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    else if (page == PSS_PAGE_CONDITIONS)
    {
        DestroyMaxConditionSparkles();
        DestroySheenSparkleSprites();
        CreateSheenSparkleSprites();
        CreateMaxConditionSparkles();
        StartConditionGraphMorph();
    }
#endif
    TryDrawExperienceProgressBar();
}

// Mon switch: PrepareMonSwitch draws the next mon off-screen/hidden,
// then ShowSwitchedMon shows everything in one VBlank
static void Task_ChangeSummaryMon(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tSummaryState)
    {
    case SWITCH_STATE_PREPARE:
        PrepareMonSwitch();
        tSummaryState = SWITCH_STATE_SWAP;
        break;
    case SWITCH_STATE_SWAP:
        ShowSwitchedMon();
        tSummaryState = SWITCH_STATE_START_ANIM;
        break;
    case SWITCH_STATE_START_ANIM:
        gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].sDelayAnim = 0;
        tSummaryState = SWITCH_STATE_DONE;
        break;
    case SWITCH_STATE_DONE:
        if (!MenuHelpers_ShouldWaitForLinkRecv())
        {
            tSummaryState = SWITCH_STATE_PREPARE;
            gTasks[taskId].func = Task_HandleInput;
        }
        break;
    }
}

static s8 AdvanceMonIndex(s8 delta)
{
    struct Pokemon *mon = sMonSummaryScreen->monList.mons;
    u8 index = sMonSummaryScreen->curMonIndex;
    u8 numMons = sMonSummaryScreen->maxMonIndex + 1;
    delta += numMons;

    index = (index + delta) % numMons;

    // skip over any Eggs unless on the Info Page
    if (sMonSummaryScreen->currPageIndex != PSS_PAGE_INFO)
        while (GetMonData(&mon[index], MON_DATA_IS_EGG))
            index = (index + delta) % numMons;

    // to avoid "scrolling" to the same Pokemon
    if (index == sMonSummaryScreen->curMonIndex)
        return -1;
    else
        return index;
}

static s8 AdvanceMultiBattleMonIndex(s8 delta)
{
    struct Pokemon *mons = sMonSummaryScreen->monList.mons;
    s8 index, arrId = 0;
    u8 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (sMultiBattleOrder[i] == sMonSummaryScreen->curMonIndex)
        {
            arrId = i;
            break;
        }
    }

    while (TRUE)
    {
        const s8 *order = sMultiBattleOrder;

        arrId += delta;
        if (arrId < 0 || arrId >= PARTY_SIZE)
            return -1;
        index = order[arrId];
        if (IsValidToViewInMulti(&mons[index]) == TRUE)
            return index;
    }
}

static bool8 IsValidToViewInMulti(struct Pokemon *mon)
{
    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
        return FALSE;
    else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_INFO || !GetMonData(mon, MON_DATA_IS_EGG))
        return TRUE;
    else
        return FALSE;
}

enum PageFadeState
{
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    PAGE_FADE_GRAPH_OUT,
    PAGE_FADE_GRAPH_CLOSE,
#endif
    PAGE_FADE_TEXT_OUT,
    PAGE_FADE_PANEL_OUT,
    PAGE_FADE_SWAP,
    PAGE_FADE_PANEL_IN,
    PAGE_FADE_WAIT_TEXT,
    PAGE_FADE_TEXT_IN,
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    PAGE_FADE_GRAPH_IN,
    PAGE_FADE_GRAPH_WAIT,
#endif
    PAGE_FADE_END,
};

enum IconFadeState
{
    ICON_FADE_OUT,
    ICON_FADE_SWAP,
    ICON_FADE_IN,
};

#define tPageState      data[8]
#define tPageAlpha      data[9]
#define tTargetPage     data[10]

#define tIconFadeState      data[8]
#define tIconFadeCoeff      data[9]
#define tIconFadeTarget     data[10]
#define tIconFadeGroupPal   data[11]

static void ChangePage(u8 taskId, s8 delta)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    s16 *data = gTasks[taskId].data;
    s32 page = sMonSummaryScreen->currPageIndex;

    if (summary->isEgg)
        return;

    PlaySE(SE_SELECT);

    if (delta == -1 && page == sMonSummaryScreen->minPageIndex)
    {
        page = sMonSummaryScreen->maxPageIndex + 1;
    }
    else if (delta == 1 && page == sMonSummaryScreen->maxPageIndex)
    {
        page = sMonSummaryScreen->minPageIndex - 1;
    }

    page += delta;

#if !SWSH_SUMMARY_SHOW_CONTEST_PAGES
    if (page == PSS_PAGE_CONTEST_MOVES)
    {
        page += delta;
    }
#endif

    DrawPageIndicator(page);
    AnimatePageArrow(delta);

    if (page == PSS_PAGE_SKILLS)
    {
        gMoveRelearnerState = MOVE_RELEARNER_LEVEL_UP_MOVES;
        UpdateMoveRelearnerState();
    }
    if (IS_MOVE_PAGE(page) && sMonSummaryScreen->mode != SUMMARY_MODE_SELECT_MOVE)
    {
        UpdateMoveRelearnerState();
    }
    PrintPagePrompt(page);

    bool32 keepMoveSlots = IS_MOVE_PAGE(sMonSummaryScreen->currPageIndex) && IS_MOVE_PAGE(page);

    if (keepMoveSlots)
    {
        struct Sprite *focusIcon = GetFocusedMoveTypeIcon();

        tIconFadeState = ICON_FADE_OUT;
        tIconFadeCoeff = 0;
        tIconFadeTarget = page;
        if (focusIcon != NULL)
        {
            struct SpritePalette focusPal = {&gPlttBufferUnfaded[OBJ_PLTT_ID(focusIcon->oam.paletteNum)], TAG_MOVE_ICON_FOCUS_PAL};

            tIconFadeGroupPal = focusIcon->oam.paletteNum;
            focusIcon->oam.paletteNum = LoadSpritePalette(&focusPal);
        }
        SetTaskFuncWithFollowupFunc(taskId, Task_MoveIconFade, gTasks[taskId].func);
        return;
    }

    tTargetPage = page;
    tPageAlpha = PSS_FADE_MAX;
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    tPageState = (sMonSummaryScreen->currPageIndex == PSS_PAGE_CONDITIONS) ? PAGE_FADE_GRAPH_OUT : PAGE_FADE_TEXT_OUT;
#else
    tPageState = PAGE_FADE_TEXT_OUT;
#endif
    BeginTransitionBlend();
    if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_CURSOR] != SPRITE_NONE)
    {
        SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_MOVE_CURSOR, TRUE);
    }
    SetTaskFuncWithFollowupFunc(taskId, Task_PageFade, gTasks[taskId].func);
}

static void SwapPage(u8 newPage, bool32 keepMoveSlots)
{
    ClearPageWindowTilemaps(sMonSummaryScreen->currPageIndex);
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    if (sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
        DestroyContestHearts();

#endif
    if (!keepMoveSlots)
    {
        if (sMonSummaryScreen->currPageIndex == PSS_PAGE_SKILLS)
        {
            DestroyDynamaxLevelSprites();
        }
        else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_INFO)
        {
            DestroyHeldItemIconSprite();
            DestroySpriteInArray(SWSH_SPRITE_ARR_ID_POKERUS_CURED);
            DestroySpriteInArray(SWSH_SPRITE_ARR_ID_SHINY);
            DestroySpriteInArray(SWSH_SPRITE_ARR_ID_FRIENDSHIP);
        }
        else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES)
        {
            DestroyMoveSlotSprites();
        }
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
        else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_CONDITIONS)
        {
            DestroyMaxConditionSparkles();
            DestroySheenSparkleSprites();
            FreeSpriteTilesByTag(TAG_CONDITION_SPARKLE);
            DestroyContestCategoryIcons();
        }
#endif
        else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
        {
            DestroyMoveSlotSprites();
        }
    }

    sMonSummaryScreen->currPageIndex = newPage;
    LoadPageBg1Map(newPage);
    TryDrawExperienceProgressBar();
    if (keepMoveSlots)
    {
        SetTypeIcons();
    }
    else if (!IS_CONDITIONS_PAGE(newPage))
    {
        CreateTextPrinterTask(newPage);
    }
}

static void FinishPageSwap(bool32 keepMoveSlots)
{
    u8 page = sMonSummaryScreen->currPageIndex;

    if (keepMoveSlots && sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE
     && (sMonSummaryScreen->newMove != MOVE_NONE || sMonSummaryScreen->firstMoveIndex != MAX_MON_MOVES))
    {
        PrintMoveDescription(sMonSummaryScreen->firstMoveIndex == MAX_MON_MOVES
            ? sMonSummaryScreen->newMove
            : sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex]);
    }

    PutPageWindowTilemaps(page);

    SetTypeIcons();
    TrySetInfoPageIcons();
    if (page == PSS_PAGE_SKILLS)
    {
        CreateDynamaxLevelSprites();
    }
    else if (IS_MOVE_PAGE(page) && !keepMoveSlots)
    {
        CreateMoveSlotSprites();
    }

    if (page == PSS_PAGE_INFO)
    {
        sMonSummaryScreen->markingsSprite->invisible = FALSE;
    }
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    if (page == PSS_PAGE_CONDITIONS)
    {
        CreateConditionsPageCategoryIcons();
        CreateSheenSparkleSprites();
        CreateMaxConditionSparkles();
    }
#endif
}

static void Task_PageFade(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 page = sMonSummaryScreen->currPageIndex;

    switch (tPageState)
    {
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    case PAGE_FADE_GRAPH_OUT:
        DestroyTextPrinterTask(PSS_PAGE_CONDITIONS);
        sMonSummaryScreen->graphAlpha -= min(PSS_FADE_STEP, sMonSummaryScreen->graphAlpha);
        SetGraphBlend(sMonSummaryScreen->graphAlpha);
        if (sMonSummaryScreen->graphAlpha == 0)
        {
            FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, PSS_TILEMAP_SIDE, PSS_TILEMAP_SIDE);
            ScheduleBgCopyTilemapToVram(0);
            tPageState = PAGE_FADE_GRAPH_CLOSE;
        }
        break;
    case PAGE_FADE_GRAPH_CLOSE:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            CloseConditionsPage();
            tPageState = PAGE_FADE_TEXT_OUT;
        }
        break;
#endif
    case PAGE_FADE_TEXT_OUT:
        if (tPageAlpha == PSS_FADE_MAX)
        {
            SetPageSpritesBlend(TRUE);
        }
        if (StepFade(PSS_BLDCNT_TEXT, &tPageAlpha, FALSE))
        {
            HidePageSpecificSprites();
            HideBg(0);
            tPageAlpha = PSS_FADE_MAX;
            tPageState = IsBg1Shown(page) ? PAGE_FADE_PANEL_OUT : PAGE_FADE_SWAP;
        }
        break;
    case PAGE_FADE_PANEL_OUT:
        if (StepFade(PSS_BLDCNT_PANEL, &tPageAlpha, FALSE))
        {
            tPageState = PAGE_FADE_SWAP;
        }
        break;
    case PAGE_FADE_SWAP:
        SwapPage(tTargetPage, FALSE);
        tPageAlpha = 0;
        if (IsBg1Shown(tTargetPage))
        {
            SetFadeBlend(PSS_BLDCNT_PANEL, 0);
            ShowBg(1);
            tPageState = PAGE_FADE_PANEL_IN;
        }
        else
        {
            HideBg(1);
            tPageState = PAGE_FADE_WAIT_TEXT;
        }
        break;
    case PAGE_FADE_PANEL_IN:
        if (StepFade(PSS_BLDCNT_PANEL, &tPageAlpha, TRUE))
        {
            tPageState = PAGE_FADE_WAIT_TEXT;
        }
        break;
    case PAGE_FADE_WAIT_TEXT:
        if (!IS_CONDITIONS_PAGE(page) && FuncIsActiveTask(sTextPrinterTasks[page])
         && !(IS_MOVE_PAGE(page) && sMonSummaryScreen->mode != SUMMARY_MODE_SELECT_MOVE))
        {
            break;
        }
        FinishPageSwap(FALSE);
        ShowBg(0);
        SetPageSpritesBlend(TRUE);
        SetFadeBlend(PSS_BLDCNT_TEXT, 0);
        tPageAlpha = 0;
        tPageState = PAGE_FADE_TEXT_IN;
        break;
    case PAGE_FADE_TEXT_IN:
        if (StepFade(PSS_BLDCNT_TEXT, &tPageAlpha, TRUE))
        {
            SetPageSpritesBlend(FALSE);
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
            tPageState = (page == PSS_PAGE_CONDITIONS) ? PAGE_FADE_GRAPH_IN : PAGE_FADE_END;
#else
            tPageState = PAGE_FADE_END;
#endif
        }
        break;
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    case PAGE_FADE_GRAPH_IN:
        CreateTextPrinterTask(PSS_PAGE_CONDITIONS);
        tPageState = PAGE_FADE_GRAPH_WAIT;
        break;
    case PAGE_FADE_GRAPH_WAIT:
        if (!FuncIsActiveTask(Task_PrintConditionsPage))
        {
            tPageState = PAGE_FADE_END;
        }
        break;
#endif
    case PAGE_FADE_END:
        if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_CURSOR] != SPRITE_NONE)
        {
            SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_MOVE_CURSOR, FALSE);
            UpdateMoveSlotPalette();
        }
        EndTransitionBlend();
        SwitchTaskToFollowupFunc(taskId);
        break;
    }
}

#undef tPageState
#undef tPageAlpha
#undef tTargetPage

static struct Sprite *GetFocusedMoveTypeIcon(void)
{
    if (sMonSummaryScreen->mode != SUMMARY_MODE_SELECT_MOVE)
        return NULL;

    return &gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_TYPE + sMonSummaryScreen->firstMoveIndex]];
}

static void BlendMoveTypeIcons(u8 coeff, struct Sprite *focusIcon)
{
    BlendPalette(OBJ_PLTT_ID(MOVE_TYPES_PAL_SLOT), PLTT_ID(MOVE_TYPES_PAL_COUNT), coeff, sMoveSlot_Pals[MOVE_SLOT_FILL_COLOR]);
    if (focusIcon != NULL)
        BlendPalette(OBJ_PLTT_ID(focusIcon->oam.paletteNum), PLTT_ID(1), coeff, sMoveSlot_Pals[PLTT_ID(1) + MOVE_SLOT_FILL_COLOR]);
}

static void Task_MoveIconFade(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    struct Sprite *focusIcon = GetFocusedMoveTypeIcon();

    switch (tIconFadeState)
    {
    case ICON_FADE_OUT:
        tIconFadeCoeff += min(PSS_FADE_STEP, PSS_FADE_MAX - tIconFadeCoeff);
        BlendMoveTypeIcons(tIconFadeCoeff, focusIcon);
        if (tIconFadeCoeff == PSS_FADE_MAX)
            tIconFadeState = ICON_FADE_SWAP;
        break;
    case ICON_FADE_SWAP:
        DestroyCategoryIcon();
        SwapPage(tIconFadeTarget, TRUE);
        FinishPageSwap(TRUE);
        if (focusIcon != NULL)
        {
            u8 tempPal = IndexOfSpritePaletteTag(TAG_MOVE_ICON_FOCUS_PAL);

            tIconFadeGroupPal = focusIcon->oam.paletteNum;
            LoadPalette(&gPlttBufferUnfaded[OBJ_PLTT_ID(focusIcon->oam.paletteNum)], OBJ_PLTT_ID(tempPal), PLTT_SIZE_4BPP);
            focusIcon->oam.paletteNum = tempPal;
            BlendMoveTypeIcons(PSS_FADE_MAX, focusIcon);
        }
        tIconFadeState = ICON_FADE_IN;
        break;
    case ICON_FADE_IN:
        tIconFadeCoeff -= min(PSS_FADE_STEP, tIconFadeCoeff);
        BlendMoveTypeIcons(tIconFadeCoeff, focusIcon);
        if (tIconFadeCoeff == 0)
        {
            if (focusIcon != NULL)
            {
                focusIcon->oam.paletteNum = tIconFadeGroupPal;
                FreeSpritePaletteByTag(TAG_MOVE_ICON_FOCUS_PAL);
            }
            SwitchTaskToFollowupFunc(taskId);
        }
        break;
    }
}

#undef tIconFadeState
#undef tIconFadeCoeff
#undef tIconFadeTarget
#undef tIconFadeGroupPal

static void TryDrawExperienceProgressBar(void)
{
    if (sMonSummaryScreen->currPageIndex == PSS_PAGE_MEMO)
        DrawExperienceProgressBar(&sMonSummaryScreen->currentMon);
}


enum MoveInfoFadeState
{
    MOVE_INFO_START,
    MOVE_INFO_PANEL,
    MOVE_INFO_PRINT,
    MOVE_INFO_TEXT,
    MOVE_INFO_END,
};

#define tMoveInfoState  data[8]
#define tMoveInfoAlpha  data[9]

static void SwitchToMoveSelection(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    sMonSummaryScreen->firstMoveIndex = 0;
    sMonSummaryScreen->moveInfoShown = TRUE;

    CreateCursorSprite();
    UpdateMoveSlotPalette();
    tMoveInfoState = MOVE_INFO_START;
    tMoveInfoAlpha = 0;
    BeginTransitionBlend();
    SetTaskFuncWithFollowupFunc(taskId, Task_ShowMoveInfo, Task_HandleInput_MoveSelect);
}

static void Task_HandleInput_MoveSelect(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE)
    {
        if (JOY_REPEAT(DPAD_UP))
        {
            data[0] = MAX_MON_MOVES - 1;
            ChangeSelectedMove(data, -1, &sMonSummaryScreen->firstMoveIndex);
        }
        else if (JOY_REPEAT(DPAD_DOWN))
        {
            data[0] = MAX_MON_MOVES - 1;
            ChangeSelectedMove(data, 1, &sMonSummaryScreen->firstMoveIndex);
        }
        else if (JOY_NEW(A_BUTTON))
        {
            if (sMonSummaryScreen->lockMovesFlag == TRUE)
            {
                PlaySE(SE_SELECT);
                CloseMoveSelectMode(taskId);
            }
            else if (HasMoreThanOneMove() == TRUE)
            {
                PlaySE(SE_SELECT);
                SwitchToMovePositionSwitchMode(taskId);
            }
            else
            {
                PlaySE(SE_FAILURE);
            }
        }
        else if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            CloseMoveSelectMode(taskId);
        }
    }
}

static bool8 HasMoreThanOneMove(void)
{
    u8 i;
    for (i = 1; i < MAX_MON_MOVES; i++)
    {
        if (sMonSummaryScreen->summary.moves[i] != 0)
            return TRUE;
    }
    return FALSE;
}

static void ChangeSelectedMove(s16 *taskData, s8 direction, u8 *moveIndexPtr)
{
    s8 i, newMoveIndex;
    enum Move move;

    PlaySE(SE_SELECT);
    newMoveIndex = *moveIndexPtr;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        newMoveIndex += direction;
        if (newMoveIndex > taskData[0])
            newMoveIndex = 0;
        else if (newMoveIndex < 0)
            newMoveIndex = taskData[0];

        if (newMoveIndex == MAX_MON_MOVES)
        {
            move = sMonSummaryScreen->newMove;
            break;
        }
        move = sMonSummaryScreen->summary.moves[newMoveIndex];
        if (move != 0)
            break;
    }

    PrintMoveDescription(move);

    *moveIndexPtr = newMoveIndex;
    UpdateMoveSlotPalette();
}

static void CloseMoveSelectMode(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    DestroyCursorSprite();
    UpdateMoveSlotPalette();
    sMonSummaryScreen->moveInfoShown = FALSE;
    tMoveInfoState = MOVE_INFO_TEXT;
    tMoveInfoAlpha = PSS_FADE_MAX;
    BeginTransitionBlend();
    SetTaskFuncWithFollowupFunc(taskId, Task_HideMoveInfo, Task_HandleInput);
}

static void SwitchToMovePositionSwitchMode(u8 taskId)
{
    sMonSummaryScreen->heldMoveSlot = sMonSummaryScreen->firstMoveIndex;
    sMonSummaryScreen->secondMoveIndex = sMonSummaryScreen->heldMoveSlot;
    LiftMoveSlot(sMonSummaryScreen->heldMoveSlot);
    UpdateMoveSlotPalette();
    gTasks[taskId].func = Task_HandleInput_MoveSwitch;
}

static void Task_HandleInput_MoveSwitch(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 slot = sMonSummaryScreen->heldMoveSlot;
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
    u8 typeIconId = sMonSummaryScreen->spriteIds[slot + SWSH_SPRITE_ARR_ID_TYPE];
    u8 i;

    if (sMonSummaryScreen->heldMoveSlotAnimId != INVALID_COMFY_ANIM)
    {
        s16 animY = ReadComfyAnimValueSmooth(&gComfyAnims[sMonSummaryScreen->heldMoveSlotAnimId]);
        for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
        {
            if (spriteIds[i] != SPRITE_NONE)
                gSprites[spriteIds[i]].y = animY;
        }
        if (typeIconId != SPRITE_NONE)
            gSprites[typeIconId].y = animY;
    }

    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE)
    {
        if (JOY_REPEAT(DPAD_UP))
        {
            data[0] = MAX_MON_MOVES - 1;
            ChangeSelectedMove(data, -1, &sMonSummaryScreen->secondMoveIndex);
            AnimateLiftedSlotToTarget();
        }
        else if (JOY_REPEAT(DPAD_DOWN))
        {
            data[0] = MAX_MON_MOVES - 1;
            ChangeSelectedMove(data, 1, &sMonSummaryScreen->secondMoveIndex);
            AnimateLiftedSlotToTarget();
        }
        else if (JOY_NEW(A_BUTTON))
        {
            if (sMonSummaryScreen->firstMoveIndex == sMonSummaryScreen->secondMoveIndex)
                ExitMovePositionSwitchMode(taskId, FALSE);
            else
                ExitMovePositionSwitchMode(taskId, TRUE);
        }
        else if (JOY_NEW(B_BUTTON))
        {
            ExitMovePositionSwitchMode(taskId, FALSE);
        }
    }
}

static void ExitMovePositionSwitchMode(u8 taskId, bool8 swapMoves)
{
    enum Move move;
    u8 heldSlot = sMonSummaryScreen->heldMoveSlot;
    u8 targetSlot = (swapMoves == TRUE) ? sMonSummaryScreen->secondMoveIndex : heldSlot;

    PlaySE(SE_SELECT);
    DropMoveSlot(targetSlot);

    if (swapMoves == TRUE)
    {
        SetMoveSlotSpritesRow(targetSlot, heldSlot);
        SwapMoveSlotSpriteIds(heldSlot, targetSlot);

        if (!sMonSummaryScreen->isBoxMon)
        {
            struct Pokemon *mon = sMonSummaryScreen->monList.mons;
            SwapMonMoves(&mon[sMonSummaryScreen->curMonIndex], sMonSummaryScreen->firstMoveIndex, sMonSummaryScreen->secondMoveIndex);
        }
        else
        {
            struct BoxPokemon *boxMon = sMonSummaryScreen->monList.boxMons;
            SwapBoxMonMoves(&boxMon[sMonSummaryScreen->curMonIndex], sMonSummaryScreen->firstMoveIndex, sMonSummaryScreen->secondMoveIndex);
        }
        CopyMonToSummaryStruct(&sMonSummaryScreen->currentMon);
        SwapMovesTypeSprites(sMonSummaryScreen->firstMoveIndex, sMonSummaryScreen->secondMoveIndex);
        sMonSummaryScreen->firstMoveIndex = sMonSummaryScreen->secondMoveIndex;
    }
    SnapCursorToSlot();
    UpdateMoveSlotPalette();

    move = sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex];
    PrintMoveDescription(move);
    ScheduleBgCopyTilemapToVram(1);
    ScheduleBgCopyTilemapToVram(2);
    gTasks[taskId].func = Task_HandleInput_MoveSelect;
}

static void SwapMonMoves(struct Pokemon *mon, enum MoveSlot moveIndex1, enum MoveSlot moveIndex2)
{
    struct PokeSummary* summary = &sMonSummaryScreen->summary;

    enum Move move1 = summary->moves[moveIndex1];
    enum Move move2 = summary->moves[moveIndex2];
    u8 move1pp = summary->pp[moveIndex1];
    u8 move2pp = summary->pp[moveIndex2];
    u8 ppBonuses = summary->ppBonuses;

    // Calculate PP bonuses
    u8 ppUpMask1 = gPPUpGetMask[moveIndex1];
    u8 ppBonusMove1 = (ppBonuses & ppUpMask1) >> (moveIndex1 * 2);
    u8 ppUpMask2 = gPPUpGetMask[moveIndex2];
    u8 ppBonusMove2 = (ppBonuses & ppUpMask2) >> (moveIndex2 * 2);
    ppBonuses &= ~ppUpMask1;
    ppBonuses &= ~ppUpMask2;
    ppBonuses |= (ppBonusMove1 << (moveIndex2 * 2)) + (ppBonusMove2 << (moveIndex1 * 2));

    // Swap the moves
    SetMonData(mon, MON_DATA_MOVE1 + moveIndex1, &move2);
    SetMonData(mon, MON_DATA_MOVE1 + moveIndex2, &move1);
    SetMonData(mon, MON_DATA_PP1 + moveIndex1, &move2pp);
    SetMonData(mon, MON_DATA_PP1 + moveIndex2, &move1pp);
    SetMonData(mon, MON_DATA_PP_BONUSES, &ppBonuses);

    summary->moves[moveIndex1] = move2;
    summary->moves[moveIndex2] = move1;

    summary->pp[moveIndex1] = move2pp;
    summary->pp[moveIndex2] = move1pp;

    summary->ppBonuses = ppBonuses;
}

static void SwapBoxMonMoves(struct BoxPokemon *mon, enum MoveSlot moveIndex1, enum MoveSlot moveIndex2)
{
    struct PokeSummary* summary = &sMonSummaryScreen->summary;

    enum Move move1 = summary->moves[moveIndex1];
    enum Move move2 = summary->moves[moveIndex2];
    u8 move1pp = summary->pp[moveIndex1];
    u8 move2pp = summary->pp[moveIndex2];
    u8 ppBonuses = summary->ppBonuses;

    // Calculate PP bonuses
    u8 ppUpMask1 = gPPUpGetMask[moveIndex1];
    u8 ppBonusMove1 = (ppBonuses & ppUpMask1) >> (moveIndex1 * 2);
    u8 ppUpMask2 = gPPUpGetMask[moveIndex2];
    u8 ppBonusMove2 = (ppBonuses & ppUpMask2) >> (moveIndex2 * 2);
    ppBonuses &= ~ppUpMask1;
    ppBonuses &= ~ppUpMask2;
    ppBonuses |= (ppBonusMove1 << (moveIndex2 * 2)) + (ppBonusMove2 << (moveIndex1 * 2));

    // Swap the moves
    SetBoxMonData(mon, MON_DATA_MOVE1 + moveIndex1, &move2);
    SetBoxMonData(mon, MON_DATA_MOVE1 + moveIndex2, &move1);
    SetBoxMonData(mon, MON_DATA_PP1 + moveIndex1, &move2pp);
    SetBoxMonData(mon, MON_DATA_PP1 + moveIndex2, &move1pp);
    SetBoxMonData(mon, MON_DATA_PP_BONUSES, &ppBonuses);

    summary->moves[moveIndex1] = move2;
    summary->moves[moveIndex2] = move1;

    summary->pp[moveIndex1] = move2pp;
    summary->pp[moveIndex2] = move1pp;

    summary->ppBonuses = ppBonuses;
}

static void Task_SetHandleReplaceMoveInput(u8 taskId)
{
    SetNewMoveTypeIcon();
    CreateCursorSprite();
    UpdateMoveSlotPalette();
    gTasks[taskId].func = Task_HandleReplaceMoveInput;
}

static void Task_HandleReplaceMoveInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE)
    {
        if (gPaletteFade.active != TRUE)
        {
            if (JOY_NEW(DPAD_UP))
            {
                data[0] = 4;
                ChangeSelectedMove(data, -1, &sMonSummaryScreen->firstMoveIndex);
            }
            else if (JOY_NEW(DPAD_DOWN))
            {
                data[0] = 4;
                ChangeSelectedMove(data, 1, &sMonSummaryScreen->firstMoveIndex);
            }
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
            else if (JOY_NEW(DPAD_LEFT))
            {
                if (sMonSummaryScreen->currPageIndex != PSS_PAGE_BATTLE_MOVES)
                    ChangePage(taskId, -1);
            }
            else if (JOY_NEW(DPAD_RIGHT))
            {
                if (sMonSummaryScreen->currPageIndex != PSS_PAGE_CONTEST_MOVES)
                    ChangePage(taskId, 1);
            }
#endif
            else if (JOY_NEW(A_BUTTON))
            {
                if (CanReplaceMove() == TRUE)
                {
                    StopPokemonAnimations();
                    PlaySE(SE_SELECT);
                    sMoveSlotToReplace = sMonSummaryScreen->firstMoveIndex;
                    gSpecialVar_0x8005 = sMoveSlotToReplace;
                    gSpecialVar_Result = TRUE;
                    BeginCloseSummaryScreen(taskId);
                }
                else
                {
                    PlaySE(SE_FAILURE);
                    ShowCantForgetHMsWindow(taskId);
                }
            }
            else if (JOY_NEW(B_BUTTON))
            {
                StopPokemonAnimations();
                PlaySE(SE_SELECT);
                sMoveSlotToReplace = MAX_MON_MOVES;
                gSpecialVar_0x8005 = MAX_MON_MOVES;
                gSpecialVar_Result = FALSE;
                BeginCloseSummaryScreen(taskId);
            }
        }
    }
}

static bool8 CanReplaceMove(void)
{
    if (sMonSummaryScreen->firstMoveIndex == MAX_MON_MOVES
        || sMonSummaryScreen->newMove == MOVE_NONE
        || IsMoveHM(sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex]) != TRUE)
        return TRUE;
    else
        return FALSE;
}

static void ShowCantForgetHMsWindow(u8 taskId)
{
    PrintHMMovesCantBeForgotten();
    gTasks[taskId].func = Task_HandleInputCantForgetHMsMoves;
}

// This redraws the power/accuracy window when the player scrolls out of the "HM Moves can't be forgotten" message
static void Task_HandleInputCantForgetHMsMoves(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    enum Move move;
    if (JOY_NEW(DPAD_UP))
    {
        data[1] = 1;
        data[0] = 4;
        ChangeSelectedMove(&data[0], -1, &sMonSummaryScreen->firstMoveIndex);
        data[1] = 0;
        gTasks[taskId].func = Task_HandleReplaceMoveInput;
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        data[1] = 1;
        data[0] = 4;
        ChangeSelectedMove(&data[0], 1, &sMonSummaryScreen->firstMoveIndex);
        data[1] = 0;
        gTasks[taskId].func = Task_HandleReplaceMoveInput;
    }
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    else if (JOY_NEW(DPAD_LEFT))
    {
        if (sMonSummaryScreen->currPageIndex != PSS_PAGE_BATTLE_MOVES)
        {
            move = sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex];
            gTasks[taskId].func = Task_HandleReplaceMoveInput;
            ChangePage(taskId, -1);
        }
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (sMonSummaryScreen->currPageIndex != PSS_PAGE_CONTEST_MOVES)
        {
            move = sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex];
            gTasks[taskId].func = Task_HandleReplaceMoveInput;
            ChangePage(taskId, 1);
        }
    }
#endif
    else if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        move = sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex];
        PrintMoveDescription(move);
        ScheduleBgCopyTilemapToVram(0);
        gTasks[taskId].func = Task_HandleReplaceMoveInput;
    }
}

u8 GetMoveSlotToReplace_SwSh(void)
{
    return sMoveSlotToReplace;
}

static void SetMoveInfoSpritesBlend(bool32 blend)
{
    u8 mode = blend ? ST_OAM_OBJ_BLEND : ST_OAM_OBJ_NORMAL;
    u8 spriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY];

    if (spriteId != SPRITE_NONE)
        gSprites[spriteId].oam.objMode = mode;

#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
    for (u8 i = 0; i < CONTEST_HEART_SPRITES_COUNT; i++)
    {
        spriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CONTEST_HEARTS + i];
        if (spriteId != SPRITE_NONE)
            gSprites[spriteId].oam.objMode = mode;
    }
#endif
}

static void Task_ShowMoveInfo(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tMoveInfoState)
    {
    case MOVE_INFO_START:
        PrintBarPrompt(NULL);
        SetFadeBlend(PSS_BLDCNT_PANEL, 0);
        ShowBg(1);
        tMoveInfoState = MOVE_INFO_PANEL;
        break;
    case MOVE_INFO_PANEL:
        if (StepFade(PSS_BLDCNT_PANEL, &tMoveInfoAlpha, TRUE))
        {
            tMoveInfoState = MOVE_INFO_PRINT;
        }
        break;
    case MOVE_INFO_PRINT:
        SetFadeBlend(PSS_BLDCNT_TEXT, 0);
        if (!sMonSummaryScreen->lockMovesFlag)
        {
            PutWindowTilemap(PSS_LABEL_WINDOW_PROMPT_SWITCH);
        }
        PrintMoveDescription(sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex]);
        SetNewMoveTypeIcon();
        UpdateMoveSlotPalette();
        if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES)
            PutWindowTilemap(PSS_LABEL_WINDOW_MOVES_POWER_ACC);
        SetMoveInfoSpritesBlend(TRUE);
        tMoveInfoAlpha = 0;
        tMoveInfoState = MOVE_INFO_TEXT;
        break;
    case MOVE_INFO_TEXT:
        if (StepFade(PSS_BLDCNT_TEXT, &tMoveInfoAlpha, TRUE))
        {
            SetMoveInfoSpritesBlend(FALSE);
            tMoveInfoState = MOVE_INFO_END;
        }
        break;
    case MOVE_INFO_END:
        EndTransitionBlend();
        SwitchTaskToFollowupFunc(taskId);
        break;
    }
}

static void Task_HideMoveInfo(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tMoveInfoState)
    {
    case MOVE_INFO_TEXT:
        if (tMoveInfoAlpha == PSS_FADE_MAX)
        {
            SetMoveInfoSpritesBlend(TRUE);
        }
        if (StepFade(PSS_BLDCNT_TEXT, &tMoveInfoAlpha, FALSE))
        {
            u8 i;
            u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (MAX_MON_MOVES * MOVE_SLOT_SPRITES_COUNT)];

            ClearWindowTilemap(PSS_LABEL_WINDOW_PROMPT_SWITCH);
            PrintMoveDescription(MOVE_NONE);
            if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES)
            {
                ClearWindowTilemap(PSS_LABEL_WINDOW_MOVES_POWER_ACC);
            }
            ClearCancelText();
            for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
            {
                if (spriteIds[i] != SPRITE_NONE)
                {
                    gSprites[spriteIds[i]].invisible = TRUE;
                }
            }
            UpdateMoveSlotPalette();
            tMoveInfoAlpha = PSS_FADE_MAX;
            tMoveInfoState = MOVE_INFO_PANEL;
        }
        break;
    case MOVE_INFO_PANEL:
        if (StepFade(PSS_BLDCNT_PANEL, &tMoveInfoAlpha, FALSE))
        {
            HideBg(1);
            PrintPagePrompt(sMonSummaryScreen->currPageIndex);
            EndTransitionBlend();
            SwitchTaskToFollowupFunc(taskId);
        }
        break;
    }
}

#undef tMoveInfoState
#undef tMoveInfoAlpha

#define EXP_BAR_TILEMAP_START 519
#define EXP_BAR_TILE_EMPTY    368
#define EXP_BAR_TILE_FULL     376
#define EXP_BAR_TILE_COUNT    12

static void DrawExperienceProgressBar(struct Pokemon *unused)
{
    s64 numExpProgressBarTicks;
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    u16 *dst;
    u8 i;

    if (summary->level < MAX_LEVEL)
    {
        u32 expBetweenLevels = gExperienceTables[gSpeciesInfo[summary->species].growthRate][summary->level + 1] - gExperienceTables[gSpeciesInfo[summary->species].growthRate][summary->level];
        u32 expSinceLastLevel = summary->exp - gExperienceTables[gSpeciesInfo[summary->species].growthRate][summary->level];

        numExpProgressBarTicks = expSinceLastLevel * (EXP_BAR_TILE_COUNT * 8) / expBetweenLevels;
        if (numExpProgressBarTicks == 0 && expSinceLastLevel != 0)
            numExpProgressBarTicks = 1;
    }
    else
    {
        numExpProgressBarTicks = 0;
    }

    dst = &sMonSummaryScreen->bg1TilemapBuffer[EXP_BAR_TILEMAP_START];
    for (i = 0; i < EXP_BAR_TILE_COUNT; i++)
    {
        if (numExpProgressBarTicks > (8 - 1))
            dst[i] = EXP_BAR_TILE_FULL;
        else
            dst[i] = EXP_BAR_TILE_EMPTY + (numExpProgressBarTicks % 8);
        numExpProgressBarTicks -= 8;
        if (numExpProgressBarTicks < 0)
            numExpProgressBarTicks = 0;
    }

    ScheduleBgCopyTilemapToVram(1);
}

static void ResetWindows(void)
{
    u8 i;

    InitWindows(sSummaryTemplate);
    sMonSummaryScreen->moveNameCanvasId = AddWindow(&sMoveNameCanvasTemplate);
    sMonSummaryScreen->movePpCanvasId = AddWindow(&sMovePpCanvasTemplate);
    DeactivateAllTextPrinters();
    for (i = 0; i < PSS_LABEL_WINDOW_END; i++)
        FillWindowPixelBuffer(i, PIXEL_FILL(0));
    FillWindowPixelBuffer(PSS_LABEL_WINDOW_PROMPT, BAR_FILL);
    sMonSummaryScreen->promptText = NULL;
    sMonSummaryScreen->promptCached = FALSE;
    for (i = 0; i < ARRAY_COUNT(sMonSummaryScreen->windowIds); i++)
        sMonSummaryScreen->windowIds[i] = WINDOW_NONE;
}

static void SummaryCopyWindowToVram(u8 windowId, u32 mode)
{
    if (sMonSummaryScreen->deferDraw)
    {
        sMonSummaryScreen->windowsToCopy |= 1u << windowId;
        if (mode & COPYWIN_MAP)
        {
            sMonSummaryScreen->bgsToCopy |= 1u << GetWindowAttribute(windowId, WINDOW_BG);
        }
    }
    else
    {
        CopyWindowToVram(windowId, mode);
    }
}

static void SummaryScheduleBgCopy(u8 bg)
{
    if (sMonSummaryScreen->deferDraw)
    {
        sMonSummaryScreen->bgsToCopy |= 1u << bg;
    }
    else
    {
        ScheduleBgCopyTilemapToVram(bg);
    }
}

static void PrintTextOnWindowWithFont(u8 windowId, const u8 *string, u8 x, u8 y, u8 lineSpacing, u8 colorId, u32 fontId)
{
    u8 speed = 0;

    if (sMonSummaryScreen->deferDraw)
    {
        speed = TEXT_SKIP_DRAW;
        sMonSummaryScreen->windowsToCopy |= 1u << windowId;
    }
    AddTextPrinterParameterized4(windowId, fontId, x, y, 0, lineSpacing, sTextColors[colorId], speed, string);
}

static void PrintTextOnWindow(u8 windowId, const u8 *string, u8 x, u8 y, u8 lineSpacing, u8 colorId)
{
    PrintTextOnWindowWithFont(windowId, string, x, y, lineSpacing, colorId, PSS_DEFAULT_FONT);
}

static void PrintMonPortraitInfo(void)
{
    FillWindowPixelBuffer(PSS_LABEL_WINDOW_PORTRAIT_INFO, BAR_FILL);
    if (!sMonSummaryScreen->summary.isEgg)
        PrintNotEggInfo();
    else
        PrintEggInfo();
    SummaryScheduleBgCopy(2);
}

static void PrintNotEggInfo(void)
{
    struct Pokemon *mon = &sMonSummaryScreen->currentMon;
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    u32 statusIcon = GetStatusIcon(mon);

    // print nickname
    if (BXPY_SummaryScreen_HideSpecies(sMonSummaryScreen->mode))
        StringCopy(gStringVar1, gText_ThreeQuestionMarks);
    else
        GetMonNickname(mon, gStringVar1);

    PrintTextOnWindow(PSS_LABEL_WINDOW_PORTRAIT_INFO, gStringVar1, 6, 1, 0, COLORID_BAR);

    // See CreateGenderSprite function, not using gender symbols (text)
    // PrintGenderSymbol(mon, summary->species2);

    if (SWSH_SUMMARY_STATUS_ICON_FADE)
    {
        u8 *txtPtr = StringCopy(gStringVar2, gText_LevelSymbol);

        if (BXPY_SummaryScreen_ShouldHideEnemyLevel(sMonSummaryScreen->mode))
            StringCopy(txtPtr, gText_ThreeQuestionMarks);
        else
            ConvertIntToDecimalStringN(txtPtr, summary->level, STR_CONV_MODE_LEFT_ALIGN, 3);

        PrintTextOnWindowWithFont(PSS_LABEL_WINDOW_PORTRAIT_INFO, gStringVar2, 74, 1, 0, COLORID_BAR, FONT_SMALL_NARROW);
    }
    // print level only if no status condition
    else if (statusIcon == STATUS_ICON_NONE)
    {
        // Convert level number to string
        if (BXPY_SummaryScreen_ShouldHideEnemyLevel(sMonSummaryScreen->mode))
            StringCopy(gStringVar2, gText_ThreeQuestionMarks);
        else
            ConvertIntToDecimalStringN(gStringVar2, summary->level, STR_CONV_MODE_LEFT_ALIGN, 3);

        // Print "Lv." with FONT_NORMAL
        PrintTextOnWindowWithFont(PSS_LABEL_WINDOW_PORTRAIT_INFO, sText_Lv, 74, 1, 0, COLORID_BAR, FONT_SMALL_NARROWER);
        // Print the level number with FONT_SHORT_NARROW, positioned after "Lv." (10) + space (1)
        PrintTextOnWindow(PSS_LABEL_WINDOW_PORTRAIT_INFO, gStringVar2, 74 + 10 + 1, 1, 0, COLORID_BAR);
    }

    PutWindowTilemap(PSS_LABEL_WINDOW_PORTRAIT_INFO);
}

static void PrintEggStepsRemaining(void)
{
    u32 eggCycles = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_FRIENDSHIP);
    bool32 isPartyEgg = (!sMonSummaryScreen->isBoxMon
                        && sMonSummaryScreen->mode != SUMMARY_MODE_BOX_CURSOR);
    u32 stepsInCurrentCycle = isPartyEgg ? gSaveBlock1Ptr->daycare.stepCounter : 0;

    #if P_EGG_CYCLE_LENGTH >= GEN_8
        u32 stepsPerCycle = 128;
    #elif P_EGG_CYCLE_LENGTH == GEN_5 || P_EGG_CYCLE_LENGTH == GEN_6
        u32 stepsPerCycle = 257;
    #elif P_EGG_CYCLE_LENGTH == GEN_4
        u32 stepsPerCycle = 255;
    #else // GEN_3 or GEN_7
        u32 stepsPerCycle = 256;
    #endif

    // Handle fast-hatching abilities like Flame Body, etc.
    u8 cyclesToSubtract = (isPartyEgg && DoesPartyHaveIncubatorMon()) ? 2 : 1;
    u32 stepsRemaining;

    // Calculate how many actual step cycles are needed
    // 1. Round up division
    // 2. Add 1 for the last cycle (GF Jank?)
    u32 cyclesNeeded = ((eggCycles + cyclesToSubtract - 1) / cyclesToSubtract) + 1;
    stepsRemaining = ((cyclesNeeded) * stepsPerCycle) - stepsInCurrentCycle;

    ConvertIntToDecimalStringN(gStringVar1, stepsRemaining, STR_CONV_MODE_LEFT_ALIGN, 5);
    DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, gStringVar1);
    DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar1, sEggStepsLayout);

    u8 stringXPos = GetStringRightAlignXOffset(PSS_DEFAULT_FONT, gStringVar1, 80) + 24;
    PrintTextOnWindow(PSS_LABEL_WINDOW_PORTRAIT_INFO, gStringVar1, stringXPos, 1, 0, COLORID_BAR);
}

static void PrintEggInfo(void)
{
    // GetMonNickname(&sMonSummaryScreen->currentMon, gStringVar1);
    StringCopy(gStringVar1, sText_Egg);
    PrintTextOnWindow(PSS_LABEL_WINDOW_PORTRAIT_INFO, gStringVar1, 4, 1, 0, COLORID_BAR);
    PrintEggStepsRemaining();
    PutWindowTilemap(PSS_LABEL_WINDOW_PORTRAIT_INFO);
}

// Functions
static void LoadGenderGfx(void)
{
    if (GetSpriteTileStartByTag(TAG_GENDER_ICON) == 0xFFFF)
    {
        LoadCompressedSpriteSheet(&sSpriteSheet_GenderIcons);
    }
}

static void CreateGenderSprite(struct Pokemon *mon, enum Species species)
{
    u8 *spriteId = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_GENDER];
    u8 gender;

    if (*spriteId == SPRITE_NONE)
    {
        LoadGenderGfx();
        *spriteId = CreateSprite(&sSpriteTemplate_GenderIcons, 231, 17, SUBPRIORITY_GENDER);
    }

    if (species != SPECIES_NIDORAN_M
     && species != SPECIES_NIDORAN_F
     && !sMonSummaryScreen->summary.isEgg
     && !BXPY_SummaryScreen_ShouldHideEnemyGender(sMonSummaryScreen->mode))
    {
        gender = GetMonGender(mon);
        if (gender == MON_MALE || gender == MON_FEMALE)
        {
            u8 animIndex = (gender == MON_MALE) ? 1 : 0;
            StartSpriteAnim(&gSprites[*spriteId], animIndex);
            SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_GENDER, FALSE);
        }
        else
        {
            SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_GENDER, TRUE);
        }
    }
    else
    {
        SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_GENDER, TRUE);
    }
}

static void PrintPagePrompts(void)
{
    u8 page = sMonSummaryScreen->currPageIndex;

    PrintRightAlignedPrompt(PSS_LABEL_WINDOW_PROMPT_SWITCH, COMPOUND_STRING("{A_BUTTON} Switch"), 60, COLORID_BAR);

    PutWindowTilemap(PSS_LABEL_WINDOW_PROMPT);
    ScheduleBgCopyTilemapToVram(2);
    if (IS_MOVE_PAGE(page) && sMonSummaryScreen->mode != SUMMARY_MODE_SELECT_MOVE)
    {
        UpdateMoveRelearnerState();
    }
    PrintPagePrompt(page);
}

static void PutPageWindowTilemaps(u8 page)
{
    u8 i;

    if (page == PSS_PAGE_BATTLE_MOVES && sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
    {
        if (sMonSummaryScreen->newMove != MOVE_NONE || sMonSummaryScreen->firstMoveIndex != MAX_MON_MOVES)
        {
            PutWindowTilemap(PSS_LABEL_WINDOW_MOVES_POWER_ACC);
        }
    }

    for (i = 0; i < ARRAY_COUNT(sMonSummaryScreen->windowIds); i++)
        PutWindowTilemap(sMonSummaryScreen->windowIds[i]);

    ScheduleBgCopyTilemapToVram(0);
}

static void ClearPageWindowTilemaps(u8 page)
{
    u8 i;

    if (page == PSS_PAGE_BATTLE_MOVES && sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
    {
        if (sMonSummaryScreen->newMove != MOVE_NONE || sMonSummaryScreen->firstMoveIndex != MAX_MON_MOVES)
        {
            ClearWindowTilemap(PSS_LABEL_WINDOW_MOVES_POWER_ACC);
        }
    }

    for (i = 0; i < ARRAY_COUNT(sMonSummaryScreen->windowIds); i++)
        RemoveWindowByIndex(i);

    ScheduleBgCopyTilemapToVram(0);
}

static u8 AddWindowFromTemplateList(const struct WindowTemplate *template, u8 templateId)
{
    u8 *windowIdPtr = &sMonSummaryScreen->windowIds[templateId];
    if (*windowIdPtr == WINDOW_NONE)
    {
        *windowIdPtr = AddWindow(&template[templateId]);
        FillWindowPixelBuffer(*windowIdPtr, PIXEL_FILL(0));
    }
    return *windowIdPtr;
}

static void RemoveWindowByIndex(u8 windowIndex)
{
    u8 *windowIdPtr = &sMonSummaryScreen->windowIds[windowIndex];
    if (*windowIdPtr != WINDOW_NONE)
    {
        ClearWindowTilemap(*windowIdPtr);
        RemoveWindow(*windowIdPtr);
        *windowIdPtr = WINDOW_NONE;
    }
}

static void ClearPageWindowBuffers(void)
{
    u16 i;

    for (i = 0; i < ARRAY_COUNT(sMonSummaryScreen->windowIds); i++)
    {
        u8 windowId = sMonSummaryScreen->windowIds[i];

        if (windowId != WINDOW_NONE)
        {
            FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
            if (sMonSummaryScreen->deferDraw)
            {
                sMonSummaryScreen->windowsToCopy |= 1u << windowId;
            }
        }
    }
}

static void PrintPageSpecificText(u8 pageIndex)
{
    ClearPageWindowBuffers();
    sTextPrinterFunctions[pageIndex]();
}

static void DestroyTextPrinterTask(u8 pageIndex)
{
    u8 taskId = FindTaskIdByFunc(sTextPrinterTasks[pageIndex]);
    if (taskId != TASK_NONE)
        DestroyTask(taskId);
}

static void CreateTextPrinterTask(u8 pageIndex)
{
    DestroyTextPrinterTask(pageIndex);
    CreateTask(sTextPrinterTasks[pageIndex], 16);
}

static void PrintInfoPageText(void)
{
    if (sMonSummaryScreen->summary.isEgg)
    {
        PrintMonDexNumberSpecies();
        PrintEggState();
    }
    else
    {
        PrintMonOTName();
        PrintMonOTID();
        PrintMonDexNumberSpecies();
        PrintHeldItemInfo();
        PrintMonNature();
    }
}

static void Task_PrintInfoPage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    switch (data[0])
    {
    case 1:
        PrintMonOTName();
        break;
    case 2:
        PrintMonOTID();
        break;
    case 3:
        PrintMonDexNumberSpecies();
        break;
    case 4:
        PrintHeldItemInfo();
        break;
    case 5:
        PrintMonNature();
        break;
    case 6:
        DestroyTask(taskId);
        return;
    }
    data[0]++;
}

static void PrintMonDexNumberSpecies(void)
{
    int windowId;
    struct Pokemon *mon = &sMonSummaryScreen->currentMon;
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    u16 dexNum = SpeciesToPokedexNum(BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species)); // not printing pokedex number

    windowId = AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_SPECIES);


    if (sMonSummaryScreen->summary.isEgg)
    {
        PrintTextOnWindow(windowId, gText_FiveMarks, 0, 5, 0, COLORID_NORMAL);
    }
    else
    {
        if (BXPY_SummaryScreen_HideSpecies(sMonSummaryScreen->mode))
            PrintTextOnWindow(windowId, gText_ThreeQuestionMarks, 0, 5, 0, COLORID_NORMAL);
        else if (BXPY_SummaryScreen_ShowBaseSpecies(sMonSummaryScreen->mode))
            PrintTextOnWindow(windowId, GetSpeciesName(GetBaseSpecies(summary->species2)), 0, 5, 0, COLORID_NORMAL);
        else
            PrintTextOnWindow(windowId, GetSpeciesName(summary->species2), 0, 5, 0, COLORID_NORMAL);

        if (dexNum != 0xFFFF)
        {
            u8 digitCount = (NATIONAL_DEX_COUNT > 999 && IsNationalPokedexEnabled()) ? 4 : 3;

            StringCopy(gStringVar1, &gText_NumberClear01[0]);
            ConvertIntToDecimalStringN(gStringVar2, dexNum, STR_CONV_MODE_LEADING_ZEROS, digitCount);
            StringAppend(gStringVar1, gStringVar2);
            ConvertIntToDecimalStringN(gStringVar1, dexNum, STR_CONV_MODE_LEADING_ZEROS, digitCount);

            if (!IsMonShiny(mon))
            {
                PrintTextOnWindow(windowId, gStringVar1, 76, 5, 0, COLORID_NORMAL);
            }
            else
            {
                PrintTextOnWindow(windowId, gStringVar1, 76, 5, 0, COLORID_HIGHLIGHT);
            }
        }
    }

}

static void PrintMonOTName(void)
{
    if (BXPY_IsSummaryScreenForEnemy(sMonSummaryScreen->mode))
        return;

    int windowId = AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_SPECIES);

    if (InBattleFactory() != TRUE && InSlateportBattleTent() != TRUE)
    {
        PrintTextOnWindow(windowId, sMonSummaryScreen->summary.OTName, 0, 38, 0, COLORID_NORMAL);
    }
    else
    {
        StringCopy(gStringVar1, sText_RentalPkmn);
        PrintTextOnWindow(windowId, gStringVar1, 0, 38, 0, COLORID_NORMAL);
    }
}

static void PrintMonOTID(void)
{
    if (InBattleFactory() != TRUE && InSlateportBattleTent() != TRUE && !BXPY_IsSummaryScreenForEnemy(sMonSummaryScreen->mode))
    {
        ConvertIntToDecimalStringN(gStringVar1, (u16)sMonSummaryScreen->summary.OTID, STR_CONV_MODE_LEADING_ZEROS, 5);
        PrintTextOnWindow(AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_SPECIES), gStringVar1, 71, 38, 0, COLORID_NORMAL);
    }
}

static void PrintMonNature(void)
{
    struct PokeSummary *sum = &sMonSummaryScreen->summary;
    u8 windowId = AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_SPECIES);

    DynamicPlaceholderTextUtil_Reset();

    if (sum->mintNature != sum->nature && !BXPY_ShouldHideEnemyNature(sMonSummaryScreen->mode))
    {
        BufferNatureString(1);
        DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_MintNature);
    }
    else
    {
        BufferNatureString(0);
        DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_Nature);
    }

    PrintTextOnWindow(windowId, gStringVar4, 0, 55, 0, COLORID_NORMAL);
}

static void PrintMonAbilityName(void)
{
    enum Ability ability = GetAbilityBySpecies(sMonSummaryScreen->summary.species, sMonSummaryScreen->summary.abilityNum);
    u8 y = SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL ? 4 : 2;
    const u8 *name = BXPY_ShouldHideEnemyAbility(sMonSummaryScreen->mode) ? gText_ThreeQuestionMarks : gAbilitiesInfo[ability].name;

    PrintTextOnWindow(AddWindowFromTemplateList(sPageSkillsTemplate, PSS_DATA_WINDOW_SKILLS_ABILITY), name, 48, y, 0, COLORID_NORMAL);
}

static void PrintMonAbilityDescription(void)
{
    enum Ability ability = GetAbilityBySpecies(sMonSummaryScreen->summary.species, sMonSummaryScreen->summary.abilityNum);
    u8 y = SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL ? 23 : 21;
    const u8 *description = BXPY_ShouldHideEnemyAbility(sMonSummaryScreen->mode) ? gText_ThreeQuestionMarks : gAbilitiesInfo[ability].description;
    u32 fontId = GetFontIdToFit(description, PSS_DEFAULT_FONT, 0, WIN_SKILLS_ABILITY_W * TILE_WIDTH);

    PrintTextOnWindowWithFont(AddWindowFromTemplateList(sPageSkillsTemplate, PSS_DATA_WINDOW_SKILLS_ABILITY), description, 0, y, 0, COLORID_NORMAL, fontId);
}

static const u8 *GetCharacteristicString(void)
{
    u8 ivs[6];
    u8 i;
    u8 max = 0;
    u8 tieMask = 0;
    u8 startIdx;
    u8 chosenIdx = 0xFF;

    ivs[0] = sMonSummaryScreen->summary.ivHp;
    ivs[1] = sMonSummaryScreen->summary.ivAtk;
    ivs[2] = sMonSummaryScreen->summary.ivDef;
    ivs[3] = sMonSummaryScreen->summary.ivSpeed;
    ivs[4] = sMonSummaryScreen->summary.ivSpatk;
    ivs[5] = sMonSummaryScreen->summary.ivSpdef;

    for (i = 0; i < 6; i++)
    {
        if (ivs[i] > max)
        {
            max = ivs[i];
            tieMask = (1 << i);
        }
        else if (ivs[i] == max)
        {
            tieMask |= (1 << i);
        }
    }

    if ((tieMask & (tieMask - 1)) == 0)
    {
        for (i = 0; i < 6; i++)
            if (tieMask & (1 << i))
            {
                chosenIdx = i;
                break;
            }
    }
    else
    {
        startIdx = (u8)(sMonSummaryScreen->summary.pid % 6);
        for (i = 0; i < 6; i++)
        {
            u8 idx = (startIdx + i) % 6;
            if (tieMask & (1 << idx))
            {
                chosenIdx = idx;
                break;
            }
        }
    }

    if (chosenIdx == 0xFF)
        return sText_Empty;

    u8 ivMod5 = ivs[chosenIdx] % 5;
    u16 index = (u16)chosenIdx * 5 + ivMod5;
    if (index >= MON_CHARACTERISTIC_COUNT)
        return sText_Empty;
    return sMonCharacteristicTable[index];
}

static void BufferNatureString(u8 useMint)
{
    struct PokeSummary *sum = &sMonSummaryScreen->summary;

    DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, sMemoNatureTextColor);
    DynamicPlaceholderTextUtil_SetPlaceholderPtr(1, sMemoMiscTextColor);
    if (BXPY_ShouldHideEnemyNature(sMonSummaryScreen->mode))
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(2, gText_ThreeQuestionMarks);
    else
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(2, useMint ? gNaturesInfo[sum->mintNature].name : gNaturesInfo[sum->nature].name);

    DynamicPlaceholderTextUtil_SetPlaceholderPtr(5, gText_EmptyString5);
}

static void BufferMonNatureMemo(void)
{
    BufferNatureString(0);
    DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_MemoNature);
}

static void BufferMonEncounter(void)
{
    struct PokeSummary *sum = &sMonSummaryScreen->summary;
    const u8 *text;
    bool32 locationFound = sum->metLocation < MAPSEC_NONE;
    u8 *metLevelString = Alloc(32);
    u8 *metLocationString = Alloc(32);

    GetMetLevelString(metLevelString);
    if (DoesMonOTMatchOwner() == TRUE && sum->metLevel == 0)
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(3, gText_EmptyString5);

    if (locationFound)
    {
        GetMapNameHandleAquaHideout(metLocationString, sum->metLocation);
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(4, metLocationString);
    }

    text = sText_MemoNature;

    if (DoesMonOTMatchOwner() == TRUE)
    {
        if (sum->metLevel == 0)
            text = (!locationFound) ? sText_MemoHatchedSomewhere : sText_MemoHatched;
        else
            text = (!locationFound) ? sText_MemoMetSomewhere : sText_MemoMet;
    }
    else if (sum->metLocation == METLOC_FATEFUL_ENCOUNTER)
    {
        text = sText_MemoFateful;
    }
    else if (sum->metLocation != METLOC_IN_GAME_TRADE && DidMonComeFromGBAGames())
    {
        text = (!locationFound) ? sText_MemoTraded : sText_MemoProbablyMet;
    }
    else
    {
        text = sText_MemoTraded;
    }

    DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar3, text);

    Free(metLevelString);
    Free(metLocationString);
}




static bool32 HasEncounterMemo(void)
{
    return !(InBattleFactory() == TRUE || InSlateportBattleTent() == TRUE || IsInGamePartnerMon() == TRUE);
}

static void BufferMonTrainerMemo(void)
{
    DynamicPlaceholderTextUtil_Reset();
    BufferMonNatureMemo();

    if (!HasEncounterMemo())
    {
        gStringVar3[0] = 0;
        return;
    }

    BufferMonEncounter();
}

static void PrintMonNatureMemo(void)
{
    u8 windowId = AddWindowFromTemplateList(sPageMemoTemplate, PSS_DATA_WINDOW_MEMO_NOTE);
    PrintTextOnWindow(windowId, gStringVar4, 8, 0, 0, COLORID_NORMAL);
}

static void PrintMonEncounter(void)
{
    u8 windowId = AddWindowFromTemplateList(sPageMemoTemplate, PSS_DATA_WINDOW_MEMO_NOTE);
    const u8 *buf = (gStringVar3[0] != 0) ? gStringVar3 : sText_Empty;
    PrintTextOnWindow(windowId, buf, 8, 19, 0, COLORID_NORMAL);
}

static void PrintMonCharacteristic(void)
{
    u8 windowId = AddWindowFromTemplateList(sPageMemoTemplate, PSS_DATA_WINDOW_MEMO_NOTE);
    const u8 *text = GetCharacteristicString();
    u8 y = HasEncounterMemo() ? 53 : 19; // if no encounter, move the characteristic up
    PrintTextOnWindow(windowId, text, 8, y, 0, COLORID_NORMAL);
}

static void GetMetLevelString(u8 *output)
{
    u8 level = sMonSummaryScreen->summary.metLevel;
    if (level == 0)
        level = EGG_HATCH_LEVEL;
    ConvertIntToDecimalStringN(output, level, STR_CONV_MODE_LEFT_ALIGN, 3);
    DynamicPlaceholderTextUtil_SetPlaceholderPtr(3, output);
}

static bool8 DoesMonOTMatchOwner(void)
{
    struct PokeSummary *sum = &sMonSummaryScreen->summary;
    u32 trainerId;
    u8 gender;

    if (sMonSummaryScreen->monList.mons == gParties[B_TRAINER_OPPONENT_A])
    {
        u8 multiID = GetMultiplayerId() ^ 1;
        trainerId = gLinkPlayers[multiID].trainerId & 0xFFFF;
        gender = gLinkPlayers[multiID].gender;
        StringCopy(gStringVar1, gLinkPlayers[multiID].name);
    }
    else
    {
        trainerId = GetPlayerIDAsU32() & 0xFFFF;
        gender = gSaveBlock2Ptr->playerGender;
        StringCopy(gStringVar1, gSaveBlock2Ptr->playerName);
    }

    if (gender != sum->OTGender || trainerId != (sum->OTID & 0xFFFF) || StringCompareWithoutExtCtrlCodes(gStringVar1, sum->OTName))
        return FALSE;
    else
        return TRUE;
}

static bool8 DidMonComeFromGBAGames(void)
{
    struct PokeSummary *sum = &sMonSummaryScreen->summary;
    if (sum->metGame > 0 && sum->metGame <= VERSION_LEAF_GREEN)
        return TRUE;
    return FALSE;
}

static bool8 IsInGamePartnerMon(void)
{
    if (gPartyMenu.layout == PARTY_LAYOUT_MULTI_FULL)
    {
        return FALSE;
    }
    else if (gPartyMenu.layout == PARTY_LAYOUT_MULTI_FULL_PARTNER)
    {
        return TRUE;
    }
    else if (HasAnyBattleFlags(BATTLE_TYPE_INGAME_PARTNER) && gMain.inBattle)
    {
        if (sMonSummaryScreen->curMonIndex == 1 || sMonSummaryScreen->curMonIndex == 4 || sMonSummaryScreen->curMonIndex == 5)
            return TRUE;
    }
    return FALSE;
}

static void PrintEggState(void)
{
    PrintTextOnWindow(AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_ITEM), gText_EmptyString5, 16, 4, 0, COLORID_NORMAL);
}

static void PrintSkillsPageText(void)
{
    PrintMonAbilityName();
    PrintMonAbilityDescription();
    PrintStats(SKILL_STATE_STATS);
}

// Update the task function to include stat label printing as a separate step
static void Task_PrintSkillsPage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[0])
    {
    case 1:
        PrintMonAbilityName();
        break;
    case 2:
        PrintMonAbilityDescription();
        break;
    case 3:
        PrintStats(SKILL_STATE_STATS);
        break;
    case 4:
        DestroyTask(taskId);
        return;
    }
    data[0]++;
}

static bool32 IsPartnerEnigmaBerry(void)
{
    return sMonSummaryScreen->summary.item == ITEM_ENIGMA_BERRY_E_READER
        && IsMultiBattle()
        && (sMonSummaryScreen->curMonIndex == 1 || sMonSummaryScreen->curMonIndex == 4 || sMonSummaryScreen->curMonIndex == 5);
}

static bool32 IsHeldItemCensored(void)
{
    enum BXPYTeamPreviewItemModes visibility = BXPY_SummaryScreen_ItemVisibility(sMonSummaryScreen->mode);

    return visibility == BXPY_ITEM_NO_VISIBILITY
        || (visibility == BXPY_ITEM_SHOW_POSSESSION && sMonSummaryScreen->summary.item != ITEM_NONE);
}

static void PrintHeldItemName(void)
{
    const u8 *text;
    u32 fontId;
    u8 windowId = AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_ITEM);

    if (IsHeldItemCensored())
    {
        text = BXPY_ReturnItemText(sMonSummaryScreen->summary.item);
    }
    else if (IsPartnerEnigmaBerry())
    {
        text = GetItemName(ITEM_ENIGMA_BERRY_E_READER);
    }
    else if (sMonSummaryScreen->summary.item == ITEM_NONE)
    {
        text = sText_Empty;
    }
    else
    {
        CopyItemName(sMonSummaryScreen->summary.item, gStringVar1);
        text = gStringVar1;
    }

    fontId = GetFontIdToFit(text, PSS_DEFAULT_FONT, 0, 72);
    PrintTextOnWindowWithFont(windowId, text, 74, 3, 0, COLORID_NORMAL, fontId);
}

static void FormatHeldItemDescription(void)
{
    const u8 *description;

    if (IsHeldItemCensored())
    {
        description = sText_Empty;
    }
    else if (IsPartnerEnigmaBerry())
    {
        description = GetItemDescription(ITEM_ENIGMA_BERRY_E_READER);
    }
    else if (sMonSummaryScreen->summary.item == ITEM_NONE)
    {
        description = sText_Empty;
    }
    else
    {
        description = GetItemDescription(sMonSummaryScreen->summary.item);
    }

    sMonSummaryScreen->heldItemDescFontId = FormatDescriptionByWidth(sMonSummaryScreen->heldItemDesc, sizeof(sMonSummaryScreen->heldItemDesc), WIN_INFO_ITEM_W * TILE_WIDTH, PSS_DEFAULT_FONT, description, GetFontAttribute(PSS_DEFAULT_FONT, FONTATTR_LETTER_SPACING));
}

static void PrintHeldItemDescription(void)
{
    u8 windowId = AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_ITEM);

    PrintTextOnWindowWithFont(windowId, sMonSummaryScreen->heldItemDesc, 0, 23, 2, COLORID_NORMAL, sMonSummaryScreen->heldItemDescFontId);
}

static void PrintHeldItemInfo(void)
{
    PrintHeldItemName();
    FormatHeldItemDescription();
    PrintHeldItemDescription();
}

static enum PokemonSummarySkillsMode GetBxpySkillsMode(u8 mode)
{
    switch (mode)
    {
    case SKILL_STATE_IVS:
        return SUMMARY_SKILLS_MODE_IVS;
    case SKILL_STATE_EVS:
        return SUMMARY_SKILLS_MODE_EVS;
    default:
        return SUMMARY_SKILLS_MODE_STATS;
    }
}

static void BufferStat(u8 *dst, u8 mode, u32 stat, u32 strId, u32 align)
{
    enum PokemonSummarySkillsMode skillsMode = GetBxpySkillsMode(mode);

    // Simplified BufferStat that only converts to string, no nature coloring
    if (BXPY_SummaryScreen_ShouldHideStats(sMonSummaryScreen->mode, skillsMode))
    {
        StringCopy(dst, gText_ThreeQuestionMarks);
    }
    else if (BXPY_ShouldHideEnemyIndividualValues(sMonSummaryScreen->mode, skillsMode)
          || BXPY_ShouldHideEnemyEffortValues(sMonSummaryScreen->mode, skillsMode))
    {
        StringCopy(dst, sText_QuestionMark);
    }
    else
    {
        ConvertIntToDecimalStringN(dst, stat, STR_CONV_MODE_RIGHT_ALIGN, align);
    }
    DynamicPlaceholderTextUtil_SetPlaceholderPtr(strId, dst);
}


static void PrintStats(u8 mode)
{
    FillWindowPixelBuffer(sMonSummaryScreen->windowIds[PSS_DATA_WINDOW_SKILLS_STATS], 0);
    PrintStatLabels();
    PrintStatValues(mode);
}

static void PrintStatValues(u8 mode)
{
    u16 hp, hp2, atk, def, spA, spD, spe;
    u8 windowId;

    switch (mode)
    {
    case SKILL_STATE_STATS:
    default:
        hp = sMonSummaryScreen->summary.currentHP;
        hp2 = sMonSummaryScreen->summary.maxHP;
        atk = sMonSummaryScreen->summary.atk;
        def = sMonSummaryScreen->summary.def;
        spA = sMonSummaryScreen->summary.spatk;
        spD = sMonSummaryScreen->summary.spdef;
        spe = sMonSummaryScreen->summary.speed;
        break;
    case SKILL_STATE_IVS:
        hp = sMonSummaryScreen->summary.ivHp;
        atk = sMonSummaryScreen->summary.ivAtk;
        def = sMonSummaryScreen->summary.ivDef;
        spA = sMonSummaryScreen->summary.ivSpatk;
        spD = sMonSummaryScreen->summary.ivSpdef;
        spe = sMonSummaryScreen->summary.ivSpeed;
        break;
    case SKILL_STATE_EVS:
        hp = sMonSummaryScreen->summary.evHp;
        atk = sMonSummaryScreen->summary.evAtk;
        def = sMonSummaryScreen->summary.evDef;
        spA = sMonSummaryScreen->summary.evSpatk;
        spD = sMonSummaryScreen->summary.evSpdef;
        spe = sMonSummaryScreen->summary.evSpeed;
        break;
    }

    windowId = AddWindowFromTemplateList(sPageSkillsTemplate, PSS_DATA_WINDOW_SKILLS_STATS);

    if (mode == SKILL_STATE_STATS)
    {
        u8 currentHPString[8];
        u8 maxHPString[8];

        if (BXPY_SummaryScreen_ShouldHideStats(sMonSummaryScreen->mode, GetBxpySkillsMode(mode)))
        {
            StringCopy(currentHPString, gText_ThreeQuestionMarks);
            StringCopy(maxHPString, gText_ThreeQuestionMarks);
        }
        else
        {
            ConvertIntToDecimalStringN(currentHPString, hp, STR_CONV_MODE_RIGHT_ALIGN, 3);
            ConvertIntToDecimalStringN(maxHPString, hp2, STR_CONV_MODE_RIGHT_ALIGN, 3);
        }
        DynamicPlaceholderTextUtil_Reset();
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, currentHPString);
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(1, maxHPString);
        DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sStatsHPLayout);
        AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, 72 - GetStringWidth(PSS_DEFAULT_FONT, gStringVar4, 0), 2, 0, 0, sTextColors[COLORID_NORMAL], TEXT_SKIP_DRAW, gStringVar4);
    }
    else
    {
        u8 hpString[8];
        BufferStat(hpString, mode, hp, 0, 7);
        DynamicPlaceholderTextUtil_Reset();
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, hpString);
        DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sStatsHPIVEVLayout);
        AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, 72 - GetStringWidth(PSS_DEFAULT_FONT, gStringVar4, 0), 2, 0, 0, sTextColors[COLORID_NORMAL], TEXT_SKIP_DRAW, gStringVar4);
    }

    // print other stats
    BufferStat(gStringVar1, mode, atk, 0, 3);
    AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, 144 - GetStringWidth(PSS_DEFAULT_FONT, gStringVar1, 0), 2, 0, 0, sTextColors[COLORID_NORMAL], TEXT_SKIP_DRAW, gStringVar1);

    BufferStat(gStringVar2, mode, def, 1, 3);
    AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, 72 - GetStringWidth(PSS_DEFAULT_FONT, gStringVar2, 0), 19, 0, 0, sTextColors[COLORID_NORMAL], TEXT_SKIP_DRAW, gStringVar2);

    BufferStat(gStringVar3, mode, spA, 2, 3);
    AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, 144 - GetStringWidth(PSS_DEFAULT_FONT, gStringVar3, 0), 19, 0, 0, sTextColors[COLORID_NORMAL], TEXT_SKIP_DRAW, gStringVar3);

    BufferStat(gStringVar4, mode, spD, 3, 3);
    AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, 72 - GetStringWidth(PSS_DEFAULT_FONT, gStringVar4, 0), 36, 0, 0, sTextColors[COLORID_NORMAL], TEXT_SKIP_DRAW, gStringVar4);

    u8 stringVar5[8];
    BufferStat(stringVar5, mode, spe, 4, 3);
    AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, 144 - GetStringWidth(PSS_DEFAULT_FONT, stringVar5, 0), 36, 0, 0, sTextColors[COLORID_NORMAL], TEXT_SKIP_DRAW, stringVar5);

    // Now copy everything to VRAM in one operation
    SummaryCopyWindowToVram(windowId, COPYWIN_FULL);
}

static void PrintStatLabelRange(u32 first, u32 end)
{
    u8 windowId = AddWindowFromTemplateList(sPageSkillsTemplate, PSS_DATA_WINDOW_SKILLS_STATS);
    u8 natureUpStat = gNaturesInfo[sMonSummaryScreen->summary.mintNature].statUp;
    u8 natureDownStat = gNaturesInfo[sMonSummaryScreen->summary.mintNature].statDown;

    for (u32 i = first; i < end; i++)
    {
        u8 colorId = COLORID_NORMAL;

        if (SWSH_SUMMARY_NATURE_COLORS && natureUpStat != natureDownStat && !BXPY_ShouldHideEnemyNature(sMonSummaryScreen->mode))
        {
            if (sStatLabels[i].statIndex == natureUpStat)
            {
                colorId = COLORID_STAT_UP;
            }
            else if (sStatLabels[i].statIndex == natureDownStat)
            {
                colorId = COLORID_STAT_DOWN;
            }
        }

        AddTextPrinterParameterized4(windowId, PSS_DEFAULT_FONT, sStatLabels[i].x, sStatLabels[i].y, 0, 0, sTextColors[colorId], TEXT_SKIP_DRAW, sStatLabels[i].text);
    }
}

static void PrintStatLabels(void)
{
    PrintStatLabelRange(0, ARRAY_COUNT(sStatLabels));
}

static void PrintExpPointsNextLevel(void)
{
    u32 expToNextLevel;
    struct PokeSummary *sum = &sMonSummaryScreen->summary;
    u8 windowId = AddWindowFromTemplateList(sPageMemoTemplate, PSS_DATA_WINDOW_MEMO_EXP);

    // print current exp
    ConvertIntToDecimalStringN(gStringVar1, sum->exp, STR_CONV_MODE_LEFT_ALIGN, 7);
    PrintTextOnWindow(windowId, gStringVar1, 8, 3, 0, COLORID_NORMAL);

    // print exp to next level
    if (sum->level < MAX_LEVEL)
        expToNextLevel = gExperienceTables[gSpeciesInfo[sum->species].growthRate][sum->level + 1] - sum->exp;
    else
        expToNextLevel = 0;

    ConvertIntToDecimalStringN(gStringVar1, expToNextLevel, STR_CONV_MODE_RIGHT_ALIGN, 5);
    PrintTextOnWindow(windowId, gStringVar1, 104 - GetStringWidth(PSS_DEFAULT_FONT, gStringVar1, 0), 14, 0, COLORID_NORMAL);
}

static void PrintBattleMoves(void)
{
    PrintMoveNameAndPP(0);
    PrintMoveNameAndPP(1);
    PrintMoveNameAndPP(2);
    PrintMoveNameAndPP(3);

    if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
    {
        PrintNewMoveDetailsOrCancelText();
        if (sMonSummaryScreen->firstMoveIndex == MAX_MON_MOVES)
        {
            if (sMonSummaryScreen->newMove != MOVE_NONE)
                PrintMoveDescription(sMonSummaryScreen->newMove);
        }
        else
        {
            PrintMoveDescription(sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex]);
        }
    }
}

static void Task_PrintBattleMoves(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[0])
    {
    case 1:
        PrintMoveNameAndPP(0);
        break;
    case 2:
        PrintMoveNameAndPP(1);
        break;
    case 3:
        PrintMoveNameAndPP(2);
        break;
    case 4:
        PrintMoveNameAndPP(3);
        break;
    case 5:
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
            PrintNewMoveDetailsOrCancelText();
        break;
    case 6:
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
        {
            if (sMonSummaryScreen->firstMoveIndex == MAX_MON_MOVES)
                data[1] = sMonSummaryScreen->newMove;
            else
                data[1] = sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex];
        }
        break;
    case 7:
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
        {
            if (sMonSummaryScreen->newMove != MOVE_NONE || sMonSummaryScreen->firstMoveIndex != MAX_MON_MOVES)
                PrintMoveDescription(data[1]);
        }
        break;
    case 8:
        DestroyTask(taskId);
        return;
    }
    data[0]++;
}

static void PrintMemoPageText(void)
{
    BufferMonTrainerMemo();
    PrintMonNatureMemo();
    PrintMonEncounter();
    PrintMonCharacteristic();
    PrintExpPointsNextLevel();
}

static void Task_PrintMemoPage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[0])
    {
    case 1:
        BufferMonTrainerMemo();
        break;
    case 2:
        PrintMonNatureMemo();
        break;
    case 3:
        PrintMonEncounter();
        break;
    case 4:
        PrintMonCharacteristic();
        break;
    case 5:
        PrintExpPointsNextLevel();
        break;
    case 6:
        ScheduleBgCopyTilemapToVram(0);
        break;
    case 7:
        DestroyTask(taskId);
        return;
    }
    data[0]++;
}

#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
static const struct ScanlineEffectParams sSummaryConditionGraphScanline =
{
    .dmaDest = &REG_WIN0H,
    .dmaControl = SCANLINE_EFFECT_DMACNT_32BIT,
    .initState = 1,
};
static void SummaryConditionGraph_CalcPositions(u8 *conditions, struct UCoords16 *positions)
{
    u8 lineLength, sinIdx;
    s8 posIdx;
    u16 i;

    // Cool is straight up-and-down (not angled), so no need for Sin
    lineLength = sSummaryConditionToLineLength[*(conditions++)];
    positions[GRAPH_COOL].x = SUMMARY_GRAPH_CENTER_X;
    positions[GRAPH_COOL].y = SUMMARY_GRAPH_CENTER_Y - lineLength;

    sinIdx = 64;
    posIdx = GRAPH_COOL;
    for (i = 1; i < CONDITION_COUNT; i++)
    {
        sinIdx += 51;
        if (--posIdx < 0)
            posIdx = CONDITION_COUNT - 1;

        if (posIdx == GRAPH_CUTE)
            sinIdx++;

        lineLength = sSummaryConditionToLineLength[*(conditions++)];
        positions[posIdx].x = SUMMARY_GRAPH_CENTER_X + ((lineLength * gSineTable[64 + sinIdx]) >> 8);
        positions[posIdx].y = SUMMARY_GRAPH_CENTER_Y - ((lineLength * gSineTable[sinIdx]) >> 8);

        if (posIdx <= GRAPH_CUTE && (lineLength != 32 || posIdx != GRAPH_CUTE))
            positions[posIdx].x++;
    }
}

static void SummaryConditionGraph_InitWindow(void)
{
    // BG0 is the graph fill layer; exclude it from WINOUT (always BG0, so bg param dropped vs ConditionGraph_InitWindow)
    u32 flags = (WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ) & ~WINOUT_WIN01_BG0;

    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(0, DISPLAY_WIDTH));
    SetGpuReg(REG_OFFSET_WIN1H, WIN_RANGE(0, SUMMARY_GRAPH_CENTER_X));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(SUMMARY_GRAPH_TOP_Y, SUMMARY_GRAPH_BOTTOM_Y));
    SetGpuReg(REG_OFFSET_WIN1V, WIN_RANGE(SUMMARY_GRAPH_TOP_Y, SUMMARY_GRAPH_BOTTOM_Y));
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
    SetGpuReg(REG_OFFSET_WINOUT, flags);
}

static void SummaryConditionGraph_CalcLine(struct ConditionGraph *graph, u16 *scanline, struct UCoords16 *pos1, struct UCoords16 *pos2, bool8 dir, u16 *overflowScanline)
{
    u16 i, height, top, bottom, x2;
    u16 *ptr;
    s32 x, xIncrement = 0;

    if (pos1->y < pos2->y)
    {
        top = pos1->y;
        bottom = pos2->y;
        x = pos1->x << 10;
        x2 = pos2->x;
        height = bottom - top;
        if (height != 0)
            xIncrement = ((x2 - pos1->x) << 10) / height;
    }
    else
    {
        bottom = pos1->y;
        top = pos2->y;
        x = pos2->x << 10;
        x2 = pos1->x;
        height = bottom - top;
        if (height != 0)
            xIncrement = ((x2 - pos2->x) << 10) / height;
    }

    height++;
    if (overflowScanline == NULL)
    {
        scanline += (top - SUMMARY_GRAPH_TOP_Y) * 2;
        for (i = 0; i < height; i++)
        {
            scanline[dir] = SHIFT_RIGHT_ADJUSTED(x, 10) + dir;
            x += xIncrement;
            scanline += 2;
        }

        ptr = scanline - 2;
    }
    else if (xIncrement > 0)
    {
        overflowScanline += (top - SUMMARY_GRAPH_TOP_Y) * 2;
        // Less readable than the other loops, but it has to be written this way to match.
        for (i = 0; i < height; overflowScanline[dir] = SHIFT_RIGHT_ADJUSTED(x, 10) + dir, x += xIncrement, overflowScanline += 2, i++)
        {
            if (x >= (SUMMARY_GRAPH_CENTER_X << 10))
                break;
        }

        graph->bottom = top + i;
        scanline += (graph->bottom - SUMMARY_GRAPH_TOP_Y) * 2;
        for (; i < height; i++)
        {
            scanline[dir] = SHIFT_RIGHT_ADJUSTED(x, 10) + dir;
            x += xIncrement;
            scanline += 2;
        }

        ptr = scanline - 2;
    }
    else if (xIncrement < 0)
    {
        scanline += (top - SUMMARY_GRAPH_TOP_Y) * 2;
        for (i = 0; i < height; i++)
        {
            scanline[dir] = SHIFT_RIGHT_ADJUSTED(x, 10) + dir;
            if (x < (SUMMARY_GRAPH_CENTER_X << 10))
            {
                scanline[dir] = SUMMARY_GRAPH_CENTER_X;
                break;
            }
            x += xIncrement;
            scanline += 2;
        }

        graph->bottom = top + i;
        overflowScanline += (graph->bottom - SUMMARY_GRAPH_TOP_Y) * 2;
        for (; i < height; i++)
        {
            overflowScanline[dir] = SHIFT_RIGHT_ADJUSTED(x, 10) + dir;
            x += xIncrement;
            overflowScanline += 2;
        }

        ptr = overflowScanline - 2;
    }
    else
    {
        graph->bottom = top;
        scanline += (top - SUMMARY_GRAPH_TOP_Y) * 2;
        overflowScanline += (top - SUMMARY_GRAPH_TOP_Y) * 2;
        scanline[1] = pos1->x + 1;
        overflowScanline[0] = pos2->x;
        overflowScanline[1] = SUMMARY_GRAPH_CENTER_X;
        return;
    }

    ptr[dir] = dir + x2;
}

static void SummaryConditionGraph_CalcRightHalf(struct ConditionGraph *graph)
{
    u16 i, y, bottom;

    // Calculate Cool -> Beauty line
    if (graph->curPositions[GRAPH_COOL].y < graph->curPositions[GRAPH_BEAUTY].y)
    {
        y = graph->curPositions[GRAPH_COOL].y;
        SummaryConditionGraph_CalcLine(graph, graph->scanlineRight[0], &graph->curPositions[GRAPH_COOL], &graph->curPositions[GRAPH_BEAUTY], TRUE, NULL);
    }
    else
    {
        y = graph->curPositions[GRAPH_BEAUTY].y;
        SummaryConditionGraph_CalcLine(graph, graph->scanlineRight[0], &graph->curPositions[GRAPH_BEAUTY], &graph->curPositions[GRAPH_COOL], FALSE, NULL);
    }

    // Calculate Beauty -> Cute line
    // No need for conditional, positions on the Beauty line are always above the Cute line
    SummaryConditionGraph_CalcLine(graph, graph->scanlineRight[0], &graph->curPositions[GRAPH_BEAUTY], &graph->curPositions[GRAPH_CUTE], TRUE, NULL);

    // Calculate Cute -> Smart line (includes left scanline because this crosses the halfway point)
    i = (graph->curPositions[GRAPH_CUTE].y <= graph->curPositions[GRAPH_SMART].y);
    SummaryConditionGraph_CalcLine(graph, graph->scanlineRight[0], &graph->curPositions[GRAPH_CUTE], &graph->curPositions[GRAPH_SMART], i, graph->scanlineLeft[0]);

    // Clear down to new top
    for (i = SUMMARY_GRAPH_TOP_Y; i < y; i++)
    {
        graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][0] = 0;
        graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][1] = 0;
    }

    for (i = graph->curPositions[GRAPH_COOL].y; i <= graph->bottom; i++)
        graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][0] = SUMMARY_GRAPH_CENTER_X;

    // Clear after new bottom
    bottom = max(graph->bottom, graph->curPositions[GRAPH_CUTE].y);
    for (i = bottom + 1; i <= SUMMARY_GRAPH_BOTTOM_Y; i++)
    {
        graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][0] = 0;
        graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][1] = 0;
    }

    for (i = SUMMARY_GRAPH_TOP_Y; i <= SUMMARY_GRAPH_BOTTOM_Y; i++)
    {
        if (graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][0] == 0
         && graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][1] != 0)
            graph->scanlineRight[i - SUMMARY_GRAPH_TOP_Y][0] = SUMMARY_GRAPH_CENTER_X;
    }
}

static void SummaryConditionGraph_CalcLeftHalf(struct ConditionGraph *graph)
{
    s32 i, y, bottom;

    // Calculate Cool -> Tough line
    if (graph->curPositions[GRAPH_COOL].y < graph->curPositions[GRAPH_TOUGH].y)
    {
        y = graph->curPositions[GRAPH_COOL].y;
        SummaryConditionGraph_CalcLine(graph, graph->scanlineLeft[0], &graph->curPositions[GRAPH_COOL], &graph->curPositions[GRAPH_TOUGH], FALSE, NULL);
    }
    else
    {
        y = graph->curPositions[GRAPH_TOUGH].y;
        SummaryConditionGraph_CalcLine(graph, graph->scanlineLeft[0], &graph->curPositions[GRAPH_TOUGH], &graph->curPositions[GRAPH_COOL], TRUE, NULL);
    }

    // Calculate Tough -> Smart line
    // No need for conditional, positions on the Tough line are always above the Smart line
    SummaryConditionGraph_CalcLine(graph, graph->scanlineLeft[0], &graph->curPositions[GRAPH_TOUGH], &graph->curPositions[GRAPH_SMART], FALSE, NULL);

    // Clear down to new top
    for (i = SUMMARY_GRAPH_TOP_Y; i < y; i++)
    {
        graph->scanlineLeft[i - SUMMARY_GRAPH_TOP_Y][0] = 0;
        graph->scanlineLeft[i - SUMMARY_GRAPH_TOP_Y][1] = 0;
    }

    for (i = graph->curPositions[GRAPH_COOL].y; i <= graph->bottom; i++)
        graph->scanlineLeft[i - SUMMARY_GRAPH_TOP_Y][1] = SUMMARY_GRAPH_CENTER_X;

    // Clear after new bottom
    bottom = max(graph->bottom, graph->curPositions[GRAPH_SMART].y + 1);
    for (i = bottom; i <= SUMMARY_GRAPH_BOTTOM_Y; i++)
    {
        graph->scanlineLeft[i - SUMMARY_GRAPH_TOP_Y][0] = 0;
        graph->scanlineLeft[i - SUMMARY_GRAPH_TOP_Y][1] = 0;
    }

    for (i = 0; i < SUMMARY_GRAPH_HEIGHT; i++)
    {
        if (graph->scanlineLeft[i][0] >= graph->scanlineLeft[i][1])
        {
            graph->scanlineLeft[i][1] = 0;
            graph->scanlineLeft[i][0] = 0;
        }
    }
}

static void SummaryConditionGraph_Draw(struct ConditionGraph *graph)
{
    u16 i;

    if (!graph->needsDraw)
        return;

    SummaryConditionGraph_CalcRightHalf(graph);
    SummaryConditionGraph_CalcLeftHalf(graph);

    for (i = 0; i < SUMMARY_GRAPH_HEIGHT; i++)
    {
        // Draw right half
        gScanlineEffectRegBuffers[1][(i + SUMMARY_GRAPH_TOP_Y - 1) * 2 + 0] = // double assignment
        gScanlineEffectRegBuffers[0][(i + SUMMARY_GRAPH_TOP_Y - 1) * 2 + 0] = (graph->scanlineRight[i][0] << 8) | (graph->scanlineRight[i][1]);
        // Draw left half
        gScanlineEffectRegBuffers[1][(i + SUMMARY_GRAPH_TOP_Y - 1) * 2 + 1] = // double assignment
        gScanlineEffectRegBuffers[0][(i + SUMMARY_GRAPH_TOP_Y - 1) * 2 + 1] = (graph->scanlineLeft[i][0] << 8) | (graph->scanlineLeft[i][1]);
    }

    graph->needsDraw = FALSE;
}

static bool8 SummaryConditionGraph_ResetScanline(struct ConditionGraph *graph)
{
    struct ScanlineEffectParams params;

    switch (graph->scanlineResetState)
    {
    case 0:
        ScanlineEffect_Clear();
        graph->scanlineResetState++;
        return TRUE;
    case 1:
        params = sSummaryConditionGraphScanline;
        ScanlineEffect_SetParams(params);
        graph->scanlineResetState++;
        return FALSE;
    default:
        return FALSE;
    }
}

#define sSparkleId           data[0]
#define sDelayTimer          data[1]
#define sNumExtraSparkles    data[2]
#define sCurSparkleId        data[3]
#define sNextSparkleSpriteId data[5]

static void ShowAllSheenSparkles(struct Sprite *sprite)
{
    u16 i;
    u8 id = sprite->sNextSparkleSpriteId;
    for (i = 0; i < (u16)(sprite->sNumExtraSparkles + 1); i++)
    {
        SeekSpriteAnim(&gSprites[id], 0);
        gSprites[id].invisible = FALSE;
        id = gSprites[id].sNextSparkleSpriteId;
    }
}

static void SpriteCB_SheenSparkle_DoNextAfterDelay(struct Sprite *sprite)
{
    if (++sprite->sDelayTimer > 60)
    {
        u16 i;
        u8 id = sprite->sNextSparkleSpriteId;
        sprite->sDelayTimer = 0;
        for (i = 0; i < (u16)(sprite->sNumExtraSparkles + 1); i++)
        {
            gSprites[id].sDelayTimer = (gSprites[id].sSparkleId * 16) + 1;
            gSprites[id].callback = SpriteCB_SheenSparkle;
            id = gSprites[id].sNextSparkleSpriteId;
        }
    }
}

static void SpriteCB_SheenSparkle_WaitForAllAnim(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        sprite->sDelayTimer = 0;
        sprite->callback = SpriteCB_SheenSparkle_DoNextAfterDelay;
    }
}

static void SpriteCB_SheenSparkle(struct Sprite *sprite)
{
    if (sprite->sDelayTimer != 0)
    {
        if (--sprite->sDelayTimer != 0)
            return;
        SeekSpriteAnim(sprite, 0);
        sprite->invisible = FALSE;
    }

    sprite->x = 54 + 12 * sprite->sSparkleId;
    sprite->y = 140;

    if (sprite->animEnded)
    {
        sprite->invisible = TRUE;
        if (sprite->sCurSparkleId == sprite->sNumExtraSparkles)
        {
            if (sprite->sCurSparkleId == MAX_CONDITION_SPARKLES - 1)
            {
                ShowAllSheenSparkles(sprite);
                sprite->callback = SpriteCB_SheenSparkle_WaitForAllAnim;
            }
            else
            {
                sprite->callback = SpriteCB_SheenSparkle_DoNextAfterDelay;
            }
        }
        else
        {
            sprite->callback = SpriteCallbackDummy;
        }
    }
}

static void InitSummarySparkles(u8 count, struct Sprite **sprites)
{
    u16 i;
    for (i = 0; i < MAX_CONDITION_SPARKLES; i++)
    {
        if (sprites[i] == NULL)
            break;
        sprites[i]->sSparkleId = i;
        sprites[i]->sDelayTimer = (i * 16) + 1;
        sprites[i]->sNumExtraSparkles = count;
        sprites[i]->sCurSparkleId = i;
        if (count != MAX_CONDITION_SPARKLES - 1)
        {
            sprites[i]->callback = SpriteCB_SheenSparkle;
        }
        else
        {
            sprites[i]->x = 54 + 12 * i;
            sprites[i]->y = 140;
            sprites[i]->callback = SpriteCB_SheenSparkle_WaitForAllAnim;
            sprites[i]->invisible = FALSE;
        }
    }
    if (count == MAX_CONDITION_SPARKLES - 1)
    {
        ShowAllSheenSparkles(sprites[0]);
    }
}

static void CreateSheenSparkleSprites(void)
{
    struct SpriteSheet sheet;
    struct SpritePalette pal;
    u8 sheen = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_SHEEN);
    u8 count = GET_NUM_CONDITION_SPARKLES(sheen);
    u16 i, firstSpriteId = 0;
    struct Sprite **sparkles = sMonSummaryScreen->conditionSparkles;

    if (GetSpriteTileStartByTag(TAG_CONDITION_SPARKLE) == TAG_NONE)
    {
        LoadConditionSparkle(&sheet, &pal);
        LoadSpriteSheet(&sheet);
    }

    for (i = 0; i < (u16)(count + 1); i++)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_SheenSparkle, 54 + 12 * i, 140, SUBPRIORITY_CONDITION_SPARKLE);
        if (spriteId != MAX_SPRITES)
        {
            sparkles[i] = &gSprites[spriteId];
            sparkles[i]->invisible = TRUE;
            if (i != 0)
                sparkles[i - 1]->sNextSparkleSpriteId = spriteId;
            else
                firstSpriteId = spriteId;
        }
        else
        {
            break;
        }
    }

    sparkles[count]->sNextSparkleSpriteId = firstSpriteId;
    InitSummarySparkles(count, sparkles);
}

static void DestroySheenSparkleSprites(void)
{
    u16 i;
    struct Sprite **sparkles = sMonSummaryScreen->conditionSparkles;
    for (i = 0; i < MAX_CONDITION_SPARKLES; i++)
    {
        if (sparkles[i] != NULL)
        {
            DestroySprite(sparkles[i]);
            sparkles[i] = NULL;
        }
        else
        {
            break;
        }
    }
}

#undef sSparkleId
#undef sDelayTimer
#undef sNumExtraSparkles
#undef sCurSparkleId
#undef sNextSparkleSpriteId

#define MAX_COND_SPARKLE_DELAY 60

static void SpriteCB_MaxCondSparkle(struct Sprite *sprite)
{
    if (sprite->data[0] != 0)
    {
        if (--sprite->data[0] == 0)
        {
            sprite->invisible = FALSE;
            SeekSpriteAnim(sprite, 0);
        }
        return;
    }
    if (sprite->animEnded)
    {
        sprite->invisible = TRUE;
        sprite->data[0] = MAX_COND_SPARKLE_DELAY;
    }
}

#undef MAX_COND_SPARKLE_DELAY

static const u8 sConditionMonData[CONTEST_CATEGORIES_COUNT] =
{
    [CONTEST_CATEGORY_COOL]   = MON_DATA_COOL,
    [CONTEST_CATEGORY_BEAUTY] = MON_DATA_BEAUTY,
    [CONTEST_CATEGORY_CUTE]   = MON_DATA_CUTE,
    [CONTEST_CATEGORY_SMART]  = MON_DATA_SMART,
    [CONTEST_CATEGORY_TOUGH]  = MON_DATA_TOUGH,
};

static void CreateMaxConditionSparkles(void)
{
    u8 i;
    for (i = 0; i < CONTEST_CATEGORIES_COUNT; i++)
    {
        u8 arrId = SWSH_SPRITE_ARR_ID_MAX_COND_SPARKLE + i;
        sMonSummaryScreen->spriteIds[arrId] = SPRITE_NONE;
        if (GetMonData(&sMonSummaryScreen->currentMon, sConditionMonData[i]) == MAX_CONDITION)
        {
            struct Sprite *icon = &gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CONTEST_CATEGORY + i]];
            u8 spriteId = CreateSprite(&sSpriteTemplate_MaxCondSparkle,
                                       icon->x + 16, icon->y - 4,
                                       SUBPRIORITY_CONDITION_SPARKLE);
            if (spriteId != MAX_SPRITES)
                sMonSummaryScreen->spriteIds[arrId] = spriteId;
        }
    }
}

static void DestroyMaxConditionSparkles(void)
{
    u8 i;
    for (i = 0; i < CONTEST_CATEGORIES_COUNT; i++)
    {
        u8 arrId = SWSH_SPRITE_ARR_ID_MAX_COND_SPARKLE + i;
        if (sMonSummaryScreen->spriteIds[arrId] != SPRITE_NONE)
        {
            DestroySprite(&gSprites[sMonSummaryScreen->spriteIds[arrId]]);
            sMonSummaryScreen->spriteIds[arrId] = SPRITE_NONE;
        }
    }
}

static void CreateConditionsPageCategoryIcons(void)
{
    static const u8 xCoords[CONTEST_CATEGORIES_COUNT] = {81, 123, 109, 53, 38};
    static const u8 yCoords[CONTEST_CATEGORIES_COUNT] = {40,  61, 117, 117, 61};
    u8 i;
    for (i = 0; i < CONTEST_CATEGORIES_COUNT; i++)
    {
        u8 arrId = SWSH_SPRITE_ARR_ID_CONTEST_CATEGORY + i;
        sMonSummaryScreen->spriteIds[arrId] = CreateSprite(&sSpriteTemplate_MoveTypes, xCoords[i], yCoords[i], SUBPRIORITY_CONDITION_ICON);
        StartSpriteAnim(&gSprites[sMonSummaryScreen->spriteIds[arrId]], NUMBER_OF_MON_TYPES + i);
        gSprites[sMonSummaryScreen->spriteIds[arrId]].oam.paletteNum = gContestCategoryInfo[i].palette;
        gSprites[sMonSummaryScreen->spriteIds[arrId]].oam.priority = SPRITE_PRIORITY_0;
    }
}

static void DestroyContestCategoryIcons(void)
{
    u8 i;
    for (i = 0; i < CONTEST_CATEGORIES_COUNT; i++)
    {
        u8 arrId = SWSH_SPRITE_ARR_ID_CONTEST_CATEGORY + i;
        if (sMonSummaryScreen->spriteIds[arrId] != SPRITE_NONE)
        {
            DestroySprite(&gSprites[sMonSummaryScreen->spriteIds[arrId]]);
            sMonSummaryScreen->spriteIds[arrId] = SPRITE_NONE;
        }
    }
}

static void PrintConditionsPageText(void)
{
}

static void SetGraphBlend(u8 alpha)
{
    SetGpuReg(REG_OFFSET_BLDCNT, PSS_BLDCNT_GRAPH);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(alpha, max(PSS_FADE_MAX - alpha, GRAPH_BLEND_EVB)));
}

static void CalcConditionGraphTarget(struct ConditionGraph *graph)
{
    graph->conditions[0][CONDITION_COOL]   = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_COOL);
    graph->conditions[0][CONDITION_TOUGH]  = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_TOUGH);
    graph->conditions[0][CONDITION_SMART]  = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_SMART);
    graph->conditions[0][CONDITION_CUTE]   = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_CUTE);
    graph->conditions[0][CONDITION_BEAUTY] = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_BEAUTY);
    SummaryConditionGraph_CalcPositions(graph->conditions[0], graph->savedPositions[0]);
}

static void Task_PrintConditionsPage(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    struct ConditionGraph *graph = &sMonSummaryScreen->conditionGraph;
    struct UCoords16 center[CONDITION_COUNT];
    u8 i;

    switch (data[0])
    {
    case 0:
        CalcConditionGraphTarget(graph);
        for (i = 0; i < CONDITION_COUNT; i++)
        {
            center[i].x = SUMMARY_GRAPH_CENTER_X;
            center[i].y = SUMMARY_GRAPH_CENTER_Y;
        }
        ConditionGraph_SetNewPositions(graph, center, graph->savedPositions[0]);
        ConditionGraph_InitResetScanline(graph);
#if SWSH_SUMMARY_STATUS_ICON_FADE
        SetStatusIconFadeSuspended(TRUE);
#endif
        SetGraphBlend(sMonSummaryScreen->graphAlpha);
        SummaryConditionGraph_InitWindow();
        break;
    case 1:
        if (SummaryConditionGraph_ResetScanline(graph))
        {
            data[0]--;
        }
        else
        {
            ScanlineEffect_InitHBlankDmaTransfer();
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
        }
        break;
    case 2:
        FillBgTilemapBufferRect(0, SUMMARY_GRAPH_FILL_TILE, 0, 0, PSS_TILEMAP_SIDE, PSS_TILEMAP_SIDE, SUMMARY_GRAPH_FILL_PALETTE);
        ScheduleBgCopyTilemapToVram(0);
        break;
    case CONDITIONS_TASK_DRAW_GRAPH:
    {
        bool8 animating = ConditionGraph_TryUpdate(graph);
        SummaryConditionGraph_Draw(graph);
        if (sMonSummaryScreen->graphAlpha < GRAPH_BLEND_EVA)
        {
            sMonSummaryScreen->graphAlpha += min(PSS_FADE_STEP, GRAPH_BLEND_EVA - sMonSummaryScreen->graphAlpha);
            SetGraphBlend(sMonSummaryScreen->graphAlpha);
            animating = TRUE;
        }
        if (animating)
            data[0]--;
        break;
    }
    case 4:
        DestroyTask(taskId);
        return;
    }
    data[0]++;
}

static void StartConditionGraphMorph(void)
{
    struct ConditionGraph *graph = &sMonSummaryScreen->conditionGraph;
    u8 taskId = FindTaskIdByFunc(Task_PrintConditionsPage);

    CalcConditionGraphTarget(graph);
    ConditionGraph_SetNewPositions(graph, graph->curPositions, graph->savedPositions[0]);
    if (taskId == TASK_NONE)
    {
        taskId = CreateTask(Task_PrintConditionsPage, 16);
        gTasks[taskId].data[0] = CONDITIONS_TASK_DRAW_GRAPH;
    }
    else if (gTasks[taskId].data[0] > CONDITIONS_TASK_DRAW_GRAPH)
    {
        gTasks[taskId].data[0] = CONDITIONS_TASK_DRAW_GRAPH;
    }
}

static void CloseConditionsPage(void)
{
    ScanlineEffect_Stop();
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_ALL);
    sMonSummaryScreen->graphAlpha = 0;
#if SWSH_SUMMARY_STATUS_ICON_FADE
    SetStatusIconFadeSuspended(FALSE);
#endif
}
#endif

static void PrintContestMovesPageText(void)
{
    PrintMoveNameAndPP(0);
    PrintMoveNameAndPP(1);
    PrintMoveNameAndPP(2);
    PrintMoveNameAndPP(3);

    if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
    {
        PrintNewMoveDetailsOrCancelText();
        if (sMonSummaryScreen->firstMoveIndex == MAX_MON_MOVES)
        {
            if (sMonSummaryScreen->newMove != MOVE_NONE)
                PrintMoveDescription(sMonSummaryScreen->newMove);
        }
        else
        {
            PrintMoveDescription(sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex]);
        }
    }
}

static void Task_PrintContestMoves(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[0])
    {
    case 1:
        PrintMoveNameAndPP(0);
        break;
    case 2:
        PrintMoveNameAndPP(1);
        break;
    case 3:
        PrintMoveNameAndPP(2);
        break;
    case 4:
        PrintMoveNameAndPP(3);
        break;
    case 5:
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
            PrintNewMoveDetailsOrCancelText();
        break;
    case 6:
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
        {
            if (sMonSummaryScreen->firstMoveIndex == MAX_MON_MOVES)
                data[1] = sMonSummaryScreen->newMove;
            else
                data[1] = sMonSummaryScreen->summary.moves[sMonSummaryScreen->firstMoveIndex];
        }
        break;
    case 7:
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
        {
            if (sMonSummaryScreen->newMove != MOVE_NONE || sMonSummaryScreen->firstMoveIndex != MAX_MON_MOVES)
                PrintMoveDescription(data[1]);
        }
        break;
    case 8:
        DestroyTask(taskId);
        return;
    }
    data[0]++;
}

static const u8 *GetMoveSlotName(enum Move move)
{
    return BXPY_ShouldHideEnemyMoves(sMonSummaryScreen->mode) ? gText_ThreeQuestionMarks : GetMoveName(move);
}

static u8 FormatMoveSlotPP(u8 slotIndex)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    u8 pp = CalculatePPWithBonus(summary->moves[slotIndex], summary->ppBonuses, slotIndex);
    u8 ppState = GetCurrentPPToMaxPPState(summary->pp[slotIndex], pp);

    if (BXPY_ShouldHideEnemyMoves(sMonSummaryScreen->mode))
    {
        StringCopy(gStringVar1, sText_QuestionMark);
        StringCopy(gStringVar2, sText_QuestionMark);
        ppState = MOVE_SLOT_COLORID_PP_FULL - MOVE_SLOT_COLORID_PP_HALF;
    }
    else
    {
        ConvertIntToDecimalStringN(gStringVar1, summary->pp[slotIndex], STR_CONV_MODE_RIGHT_ALIGN, 2);
        ConvertIntToDecimalStringN(gStringVar2, pp, STR_CONV_MODE_RIGHT_ALIGN, 2);
    }
    DynamicPlaceholderTextUtil_Reset();
    DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, gStringVar1);
    DynamicPlaceholderTextUtil_SetPlaceholderPtr(1, gStringVar2);
    DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sMovesPPLayout);
    return MOVE_SLOT_COLORID_PP_HALF + ppState;
}

static void PrintMoveNameAndPP(enum MoveSlot slotIndex)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slotIndex * MOVE_SLOT_SPRITES_COUNT)];
    if (spriteIds[0] == SPRITE_NONE)
        return;

    u8 sp0 = spriteIds[0], sp4 = spriteIds[MOVE_SLOT_PP_SPRITE];
    enum Move move = summary->moves[slotIndex];

    FillSpriteRectColor(sp0, MOVE_SLOT_NAME_FILL_X, 0, MOVE_SLOT_NAME_FILL_W, MOVE_SLOT_SPRITE_HEIGHT, MOVE_SLOT_NAME_FILL_COLOR);
    if (move != MOVE_NONE)
        AddSpriteTextPrinterParameterized6(sp0, FONT_SMALL, MOVE_SLOT_NAME_TEXT_X, 0, 0, 0, sMoveSlotTextColors[MOVE_SLOT_COLORID_NAME], 0, GetMoveSlotName(move));

    FillSpriteRectColor(sp4, 0, 0, MOVE_SLOT_PP_FILL_W, MOVE_SLOT_SPRITE_HEIGHT, MOVE_SLOT_PP_FILL_COLOR);
    if (move != MOVE_NONE)
    {
        u8 colorId = FormatMoveSlotPP(slotIndex);
        AddSpriteTextPrinterParameterized6(sp4, FONT_SMALL, MOVE_SLOT_PP_TEXT_X, 0, 0, 0, sMoveSlotTextColors[colorId], 0, gStringVar4);
    }
}

static void TransferMoveSlotTiles(u8 spriteId, u8 canvasWindowId, u8 canvasTilesW, u8 tileX, u8 tileY, bool32 toSprite)
{
    u8 *canvas = (u8 *)GetWindowAttribute(canvasWindowId, WINDOW_TILE_DATA);
    u8 *sprite = (u8 *)OBJ_VRAM0 + gSprites[spriteId].oam.tileNum * TILE_SIZE_4BPP;
    u32 chunkSize = MOVE_SLOT_SPRITE_TILES_W * TILE_SIZE_4BPP;
    u32 i;

    for (i = 0; i < MOVE_SLOT_SPRITE_TILES_H; i++)
    {
        u8 *canvasChunk = canvas + ((tileY + i) * canvasTilesW + tileX) * TILE_SIZE_4BPP;
        u8 *spriteChunk = sprite + i * chunkSize;

        if (toSprite)
        {
            RequestDma3Copy(canvasChunk, spriteChunk, chunkSize, PSS_DMA3_COPY32);
        }
        else
        {
            CpuCopy32(spriteChunk, canvasChunk, chunkSize);
        }
    }
}

static void FillCanvasRect(u8 windowId, u32 x, u32 y, u32 width, u32 height, u32 color)
{
    u32 *tiles = (u32 *)GetWindowAttribute(windowId, WINDOW_TILE_DATA);
    u32 tilesW = GetWindowAttribute(windowId, WINDOW_WIDTH);
    u32 fill = color * 0x11111111;
    u32 xEnd = x + width;
    u32 py, tileX;

    for (py = y; py < y + height; py++)
    {
        for (tileX = x / TILE_WIDTH; tileX * TILE_WIDTH < xEnd; tileX++)
        {
            u32 start = max(x, tileX * TILE_WIDTH) - tileX * TILE_WIDTH;
            u32 end = min(xEnd, (tileX + 1) * TILE_WIDTH) - tileX * TILE_WIDTH;
            u32 mask = (end == TILE_WIDTH) ? 0xFFFFFFFF : (1u << (end * PIXEL_BITS_4BPP)) - 1;
            u32 *dst = tiles + ((py / TILE_HEIGHT) * tilesW + tileX) * (TILE_SIZE_4BPP / sizeof(u32)) + py % TILE_HEIGHT;

            mask &= ~((1u << (start * PIXEL_BITS_4BPP)) - 1);
            *dst = (*dst & ~mask) | (fill & mask);
        }
    }
}

static void StageMoveSlotText(u8 slot)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
    u8 nameCanvasId = sMonSummaryScreen->moveNameCanvasId;
    u8 ppCanvasId = sMonSummaryScreen->movePpCanvasId;
    u8 tileY = slot * MOVE_SLOT_SPRITE_TILES_H;
    u8 y = slot * MOVE_SLOT_SPRITE_HEIGHT;
    enum Move move = summary->moves[slot];
    u8 i;

    for (i = 0; i < MOVE_SLOT_NAME_SPRITES; i++)
    {
        TransferMoveSlotTiles(spriteIds[i], nameCanvasId, WIN_MOVE_NAME_CANVAS_W, i * MOVE_SLOT_SPRITE_TILES_W, tileY, FALSE);
    }
    TransferMoveSlotTiles(spriteIds[MOVE_SLOT_PP_SPRITE], ppCanvasId, WIN_MOVE_PP_CANVAS_W, 0, tileY, FALSE);

    FillCanvasRect(nameCanvasId, MOVE_SLOT_NAME_FILL_X, y, MOVE_SLOT_NAME_FILL_W, MOVE_SLOT_SPRITE_HEIGHT, MOVE_SLOT_NAME_FILL_COLOR);
    FillCanvasRect(ppCanvasId, 0, y, MOVE_SLOT_PP_FILL_W, MOVE_SLOT_SPRITE_HEIGHT, MOVE_SLOT_PP_FILL_COLOR);
    if (move != MOVE_NONE)
    {
        u8 colorId = FormatMoveSlotPP(slot);

        AddTextPrinterParameterized4(nameCanvasId, FONT_SMALL, MOVE_SLOT_NAME_TEXT_X, y, 0, 0, (const u8 *)&sMoveSlotTextColors[MOVE_SLOT_COLORID_NAME], TEXT_SKIP_DRAW, GetMoveSlotName(move));
        AddTextPrinterParameterized4(ppCanvasId, FONT_SMALL, MOVE_SLOT_PP_TEXT_X, y, 0, 0, (const u8 *)&sMoveSlotTextColors[colorId], TEXT_SKIP_DRAW, gStringVar4);
    }
}

static void CopyMoveSlotCanvasesToSprites(void)
{
    u8 slot, i;

    for (slot = 0; slot < MAX_MON_MOVES; slot++)
    {
        u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
        u8 tileY = slot * MOVE_SLOT_SPRITE_TILES_H;

        for (i = 0; i < MOVE_SLOT_NAME_SPRITES; i++)
        {
            TransferMoveSlotTiles(spriteIds[i], sMonSummaryScreen->moveNameCanvasId, WIN_MOVE_NAME_CANVAS_W, i * MOVE_SLOT_SPRITE_TILES_W, tileY, TRUE);
        }
        TransferMoveSlotTiles(spriteIds[MOVE_SLOT_PP_SPRITE], sMonSummaryScreen->movePpCanvasId, WIN_MOVE_PP_CANVAS_W, 0, tileY, TRUE);
    }
}

#define MOVES_POWER_X           6
#define MOVES_ACC_X             35
#define MOVES_POWER_ACC_WIDTH   15
#define MOVES_POWER_ACC_Y       7

static void PrintMovePowerAndAccuracy(enum Move moveIndex)
{
    const u8 *text;
    u8 xPos;
    FillWindowPixelBuffer(PSS_LABEL_WINDOW_MOVES_POWER_ACC, PIXEL_FILL(0));

    if (moveIndex != MOVE_NONE)
    {
        if (gMovesInfo[moveIndex].power < 2)
        {
            text = gText_ThreeDashes;
        }
        else
        {
            ConvertIntToDecimalStringN(gStringVar1, gMovesInfo[moveIndex].power, STR_CONV_MODE_LEFT_ALIGN, 3);
            text = gStringVar1;
        }
        if (BXPY_ShouldHideEnemyMoves(sMonSummaryScreen->mode))
            text = sText_QuestionMark;

        xPos = MOVES_POWER_X + GetStringCenterAlignXOffset(PSS_DEFAULT_FONT, text, MOVES_POWER_ACC_WIDTH);
        PrintTextOnWindow(PSS_LABEL_WINDOW_MOVES_POWER_ACC, text, xPos, MOVES_POWER_ACC_Y, 0, COLORID_NORMAL);

        if (gMovesInfo[moveIndex].accuracy == 0)
        {
            text = gText_ThreeDashes;
        }
        else
        {
            ConvertIntToDecimalStringN(gStringVar1, gMovesInfo[moveIndex].accuracy, STR_CONV_MODE_LEFT_ALIGN, 3);
            text = gStringVar1;
        }
        if (BXPY_ShouldHideEnemyMoves(sMonSummaryScreen->mode))
            text = sText_QuestionMark;

        xPos = MOVES_ACC_X + GetStringCenterAlignXOffset(PSS_DEFAULT_FONT, text, MOVES_POWER_ACC_WIDTH);
        PrintTextOnWindow(PSS_LABEL_WINDOW_MOVES_POWER_ACC, text, xPos, MOVES_POWER_ACC_Y, 0, COLORID_NORMAL);
    } else {
        text = gText_ThreeDashes;
        xPos = MOVES_POWER_X + GetStringCenterAlignXOffset(PSS_DEFAULT_FONT, text, MOVES_POWER_ACC_WIDTH);
        PrintTextOnWindow(PSS_LABEL_WINDOW_MOVES_POWER_ACC, text, xPos, MOVES_POWER_ACC_Y, 0, COLORID_NORMAL);
        xPos = MOVES_ACC_X + GetStringCenterAlignXOffset(PSS_DEFAULT_FONT, text, MOVES_POWER_ACC_WIDTH);
        PrintTextOnWindow(PSS_LABEL_WINDOW_MOVES_POWER_ACC, text, xPos, MOVES_POWER_ACC_Y, 0, COLORID_NORMAL);
    }
}

static void PrintMoveDescription(enum Move move)
{
    u8 windowId = AddWindowFromTemplateList(sPageMovesTemplate, PSS_DATA_WINDOW_MOVE_DESCRIPTION);
    u8 desc[SWSH_MAX_MOVE_DESCRIPTION_LENGTH];
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    if (move != MOVE_NONE)
    {
        if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES)
        {
            if (SWSH_SUMMARY_CATEGORY_ICONS && !BXPY_ShouldHideEnemyMoves(sMonSummaryScreen->mode))
                ShowCategoryIcon(move);

            PrintMovePowerAndAccuracy(move);

            if (BXPY_ShouldHideEnemyMoves(sMonSummaryScreen->mode))
            {
                PrintTextOnWindow(windowId, gText_ThreeQuestionMarks, 0, 4, 1, COLORID_NORMAL);
            }
            else if (SWSH_SUMMARY_AUTO_FORMAT_MOVE_DESC)
            {
                u8 descFontId;
                if (gMovesInfo[move].effect != EFFECT_PLACEHOLDER)
                    descFontId = FormatDescriptionByWidth(desc, sizeof(desc), 136, PSS_DEFAULT_FONT, gMovesInfo[move].description, GetFontAttribute(PSS_DEFAULT_FONT, FONTATTR_LETTER_SPACING));
                else
                    descFontId = FormatDescriptionByWidth(desc, sizeof(desc), 136, PSS_DEFAULT_FONT, gNotDoneYetDescription, GetFontAttribute(PSS_DEFAULT_FONT, FONTATTR_LETTER_SPACING));

                PrintTextOnWindowWithFont(windowId, desc, 0, 5, 2, COLORID_NORMAL, descFontId);
            }
            else
            {
                if (gMovesInfo[move].effect != EFFECT_PLACEHOLDER)
                    PrintTextOnWindow(windowId, gMovesInfo[move].description, 0, 4, 1, COLORID_NORMAL);
                else
                    PrintTextOnWindow(windowId, gNotDoneYetDescription, 0, 4, 1, COLORID_NORMAL);
            }
        }
        else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
        {
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
            ShowContestHearts(move);
#endif
            if (SWSH_SUMMARY_AUTO_FORMAT_MOVE_DESC)
            {
                u8 descFontId = FormatDescriptionByWidth(desc, sizeof(desc), 136, PSS_DEFAULT_FONT, gContestEffects[GetMoveContestEffect(move)].description, GetFontAttribute(PSS_DEFAULT_FONT, FONTATTR_LETTER_SPACING));
                PrintTextOnWindowWithFont(windowId, desc, 0, 5, 2, COLORID_NORMAL, descFontId);
            }
            else
            {
                PrintTextOnWindow(windowId, gContestEffects[GetMoveContestEffect(move)].description, 0, 4, 1, COLORID_NORMAL);
            }
        }
        PutWindowTilemap(windowId);
    }
    else
    {
        if (SWSH_SUMMARY_CATEGORY_ICONS)
            DestroyCategoryIcon();

        ClearWindowTilemap(windowId);
        if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES)
            PrintMovePowerAndAccuracy(MOVE_NONE);
#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
        else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
            DestroyContestHearts();
#endif
    }

    ScheduleBgCopyTilemapToVram(0);
}

static void PrintNewMoveDetailsOrCancelText(void)
{
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (MAX_MON_MOVES * MOVE_SLOT_SPRITES_COUNT)];
    if (spriteIds[0] == SPRITE_NONE)
        return;

    u8 sp0 = spriteIds[0], sp4 = spriteIds[4];

    FillSpriteRectColor(sp0, 8, 0, 80, 16, MOVE_SLOT_NAME_FILL_COLOR);

    if (sMonSummaryScreen->newMove == MOVE_NONE)
    {
        AddSpriteTextPrinterParameterized6(sp0, FONT_SMALL, 12, 0, 0, 0, sMoveSlotTextColors[MOVE_SLOT_COLORID_NAME], 0, sText_Cancel);
    }
    else
    {
        enum Move move = sMonSummaryScreen->newMove;
        AddSpriteTextPrinterParameterized6(sp0, FONT_SMALL, 12, 0, 0, 0, sMoveSlotTextColors[MOVE_SLOT_COLORID_NAME], 0, GetMoveName(move));

        FillSpriteRectColor(sp4, 0, 0, 24, 16, MOVE_SLOT_PP_FILL_COLOR);
        u8 maxPP = gMovesInfo[move].pp;
        ConvertIntToDecimalStringN(gStringVar1, maxPP, STR_CONV_MODE_RIGHT_ALIGN, 2);
        DynamicPlaceholderTextUtil_Reset();
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, gStringVar1);
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(1, gStringVar1);
        DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sMovesPPLayout);
        AddSpriteTextPrinterParameterized6(sp4, FONT_SMALL, 1, 0, 0, 0, sMoveSlotTextColors[MOVE_SLOT_COLORID_PP_FULL], 0, gStringVar4);
    }
}

static void ClearCancelText(void)
{
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (MAX_MON_MOVES * MOVE_SLOT_SPRITES_COUNT)];
    if (spriteIds[0] == SPRITE_NONE)
        return;

    u8 sp0 = spriteIds[0], sp4 = spriteIds[4];
    FillSpriteRectColor(sp0, 8, 0, 80, 12, MOVE_SLOT_NAME_FILL_COLOR);
    FillSpriteRectColor(sp4, 0, 0, 24, 12, MOVE_SLOT_PP_FILL_COLOR);
}

static void PrintHMMovesCantBeForgotten(void)
{
    u8 message[200];
    u8 windowId = AddWindowFromTemplateList(sPageMovesTemplate, PSS_DATA_WINDOW_MOVE_DESCRIPTION);
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));

    u8 msgFontId = FormatDescriptionByWidth(message, sizeof(message), 136, PSS_DEFAULT_FONT, gText_HMMovesCantBeForgotten2, GetFontAttribute(PSS_DEFAULT_FONT, FONTATTR_LETTER_SPACING));
    PrintTextOnWindowWithFont(windowId, message, 0, 5, 2, COLORID_HIGHLIGHT, msgFontId);
}

static void ShowCategoryIcon(enum Move move)
{
    if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY] == SPRITE_NONE)
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY] = CreateSprite(&sSpriteTemplate_CategoryIcons, 15, 150, SUBPRIORITY_MOVE_CATEGORY);

    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY]].invisible = FALSE;

    StartSpriteAnim(&gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY]], GetBattleMoveCategory(move));
}

static void DestroyCategoryIcon(void)
{
    if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY] != SPRITE_NONE)
        DestroySprite(&gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY]]);
    sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CATEGORY] = SPRITE_NONE;
}

static void ResetSpriteIds(void)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(sMonSummaryScreen->spriteIds); i++)
        sMonSummaryScreen->spriteIds[i] = SPRITE_NONE;
}

static void DestroySpriteInArray(u8 spriteArrayId)
{
    if (sMonSummaryScreen->spriteIds[spriteArrayId] != SPRITE_NONE)
    {
        DestroySprite(&gSprites[sMonSummaryScreen->spriteIds[spriteArrayId]]);
        sMonSummaryScreen->spriteIds[spriteArrayId] = SPRITE_NONE;
    }
}

#if SWSH_SUMMARY_SHOW_CONTEST_PAGES
static void ShowContestHearts(enum Move move)
{
    u8 stat, row;
    u8 count[CONTEST_HEART_STATS] = {0};

    if (move == MOVE_NONE)
    {
        DestroyContestHearts();
        return;
    }

    u32 effect = GetMoveContestEffect(move);
    count[0] = gContestEffects[effect].appeal;
    count[1] = gContestEffects[effect].jam;

    for (stat = 0; stat < CONTEST_HEART_STATS; stat++)
    {
        if (count[stat] == 0xFF)
            count[stat] = MAX_CONTEST_MOVE_HEARTS;
        else
            count[stat] /= 10;

        for (row = 0; row < CONTEST_HEART_ROWS; row++)
        {
            u8 *spriteId = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_CONTEST_HEARTS + stat * CONTEST_HEART_ROWS + row];
            s32 fill = min(max(count[stat] - row * CONTEST_HEARTS_PER_ROW, 0), CONTEST_HEARTS_PER_ROW);

            if (*spriteId == SPRITE_NONE)
            {
                u8 x = stat == 0 ? CONTEST_HEART_APPEAL_X : CONTEST_HEART_JAM_X;

                *spriteId = CreateSprite(&sSpriteTemplate_ContestHearts, x, CONTEST_HEART_Y + row * TILE_HEIGHT, SUBPRIORITY_CONTEST_HEARTS);
            }

            gSprites[*spriteId].invisible = (fill == 0);
            if (fill != 0)
                StartSpriteAnim(&gSprites[*spriteId], fill - 1 + stat * CONTEST_HEARTS_PER_ROW);
        }
    }
}

static void DestroyContestHearts(void)
{
    u8 i;

    for (i = 0; i < CONTEST_HEART_SPRITES_COUNT; i++)
        DestroySpriteInArray(SWSH_SPRITE_ARR_ID_CONTEST_HEARTS + i);
}
#endif

static void SetSpriteInvisibility(u8 spriteArrayId, bool8 invisible)
{
    gSprites[sMonSummaryScreen->spriteIds[spriteArrayId]].invisible = invisible;
}

static void HidePageSpecificSprites(void)
{
    // Keeps Pokemon, caught ball, and status sprites visible.
    u8 i;

    for (i = SWSH_SPRITE_ARR_ID_POKERUS_CURED; i < ARRAY_COUNT(sMonSummaryScreen->spriteIds); i++)
    {
        if (sMonSummaryScreen->spriteIds[i] != SPRITE_NONE)
            SetSpriteInvisibility(i, TRUE);
    }
    sMonSummaryScreen->markingsSprite->invisible = TRUE;
}

static void SetContestMoveTypeIcons(void)
{
    u8 i;
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (summary->moves[i] != MOVE_NONE)
        {
            u8 category = gMovesInfo[summary->moves[i]].contestCategory;
            SetTypeSpritePosAndPal(NUMBER_OF_MON_TYPES + category, 94, 29 + (i * 18), i + SWSH_SPRITE_ARR_ID_TYPE);
            gSprites[sMonSummaryScreen->spriteIds[i + SWSH_SPRITE_ARR_ID_TYPE]].oam.paletteNum = gContestCategoryInfo[category].palette;
        }
        else
        {
            SetSpriteInvisibility(i + SWSH_SPRITE_ARR_ID_TYPE, TRUE);
        }
    }
}

static void SetTypeIcons(void)
{
    switch (sMonSummaryScreen->currPageIndex)
    {
    case PSS_PAGE_INFO:
        SetMonTypeIcons();
        break;
    case PSS_PAGE_BATTLE_MOVES:
        SetMoveTypeIcons();
        SetNewMoveTypeIcon();
        UpdateMoveSlotVisibility();
        UpdateMoveSlotPalette();
        break;
    case PSS_PAGE_CONTEST_MOVES:
        SetContestMoveTypeIcons();
        SetNewMoveTypeIcon();
        UpdateMoveSlotVisibility();
        UpdateMoveSlotPalette();
        break;
    }
}

static void TrySetInfoPageIcons(void)
{
    if (sMonSummaryScreen->currPageIndex == PSS_PAGE_INFO)
    {
        SetPokerusCuredSprite();
        SetShinySprite();
        CreateHeldItemSprite();
        // // Hold off on printing friendship
        if (SWSH_SUMMARY_SHOW_FRIENDSHIP)
            SetFriendshipSprite();
    }
}

static void CreateMoveTypeIcons(void)
{
    u8 i;

    for (i = SWSH_SPRITE_ARR_ID_TERA_TYPE; i < SWSH_SPRITE_ARR_ID_TYPE + TYPE_ICON_SPRITE_COUNT; i++)
    {
        if (sMonSummaryScreen->spriteIds[i] == SPRITE_NONE)
        {
            if (i == SWSH_SPRITE_ARR_ID_TERA_TYPE)
            {
                if (SWSH_SUMMARY_SHOW_TERA_TYPE)
                    sMonSummaryScreen->spriteIds[i] = CreateSprite(&sSpriteTemplate_TeraType, 0, 0, SUBPRIORITY_TERA_ICON);
            }
            else
            {
                sMonSummaryScreen->spriteIds[i] = CreateSprite(&sSpriteTemplate_MoveTypes, 0, 0, SUBPRIORITY_TYPE_ICON);
            }
        }

        SetSpriteInvisibility(i, TRUE);
    }
}

static void SetTypeSpritePosAndPal(u8 typeId, u8 x, u8 y, u8 spriteArrayId)
{
    struct Sprite *sprite = &gSprites[sMonSummaryScreen->spriteIds[spriteArrayId]];
    StartSpriteAnim(sprite, typeId);
    if (typeId < NUMBER_OF_MON_TYPES)
        sprite->oam.paletteNum = gTypesInfo[typeId].palette;
    sprite->x = x + 16;
    sprite->y = y + 7; // shift up by 1 to accomodate gen 8 type badges
    SetSpriteInvisibility(spriteArrayId, FALSE);
}

static void SetMonTypeIcons(void)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    if (summary->isEgg)
    {
        SetTypeSpritePosAndPal(TYPE_MYSTERY, 56, 46, SWSH_SPRITE_ARR_ID_TYPE);
        SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_TYPE + 1, TRUE);
        if (SWSH_SUMMARY_SHOW_TERA_TYPE)
            SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_TERA_TYPE, TRUE);
    }
    else
    {
        enum BXPYTeamPreviewSpeciesModes visibility = BXPY_SummaryScreen_SpeciesVisibility(sMonSummaryScreen->mode);
        u32 shownSpecies = BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species);

        SetTypeSpritePosAndPal(BXPY_TransformType(visibility, gSpeciesInfo[summary->species].types[0], 0, summary->species), 56, 46, SWSH_SPRITE_ARR_ID_TYPE);
        if (GetSpeciesType(shownSpecies, 0) != GetSpeciesType(shownSpecies, 1))
        {
            SetTypeSpritePosAndPal(BXPY_TransformType(visibility, gSpeciesInfo[summary->species].types[1], 1, summary->species), 92, 46, SWSH_SPRITE_ARR_ID_TYPE + 1);
            SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_TYPE + 1, FALSE);
        }
        else
        {
            SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_TYPE + 1, TRUE);
        }
        if (SWSH_SUMMARY_SHOW_TERA_TYPE)
        {
            enum Type teraType = BXPY_ShouldHideEnemyTeraType(sMonSummaryScreen->mode) ? TYPE_MYSTERY : summary->teraType;

            SetTypeSpritePosAndPal(teraType, 124, 45, SWSH_SPRITE_ARR_ID_TERA_TYPE);
        }
    }
}

static enum BattlerId GetCurrentBattlerFromSumIndex(u32 sumIndex)
{
    for (u32 battler = B_BATTLER_0; battler < gBattlersCount; battler++)
    {
        if (!IsOnPlayerSide(battler))
            continue;

        if (gBattlerPartyIndexes[battler] == sumIndex)
            return battler;
    }

    return B_BATTLER_0;
}

static enum Type SummaryScreen_GetDynamicMoveType(struct Pokemon *mon, enum Move move, enum Type type)
{
    if (!P_SHOW_DYNAMIC_TYPES)
        return type;

    if (gBattleStruct == NULL)
        return CheckDynamicMoveType(mon, move, 0, MON_OUTSIDE_BATTLE);

    u32 partyIndex = sMonSummaryScreen->curMonIndex;
    bool32 isDouble = IsDoubleBattle();

    if ((isDouble && partyIndex > 1) || (!isDouble && partyIndex > 0))
        return CheckDynamicMoveType(mon, move, 0, MON_OUTSIDE_BATTLE);

    return CheckDynamicMoveType(mon, move, GetCurrentBattlerFromSumIndex(sMonSummaryScreen->curMonIndex), MON_IN_BATTLE);
}

static void SetMoveTypeIcons(void)
{
    u8 i;
    enum Move move;
    u32 type;
    struct PokeSummary *summary = &sMonSummaryScreen->summary;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        move = summary->moves[i];
        if (move != MOVE_NONE)
        {
            type = GetMoveType(move);
            type = SummaryScreen_GetDynamicMoveType(&sMonSummaryScreen->currentMon, move, type);
            if (BXPY_ShouldHideEnemyMoves(sMonSummaryScreen->mode))
                type = TYPE_MYSTERY;

            SetTypeSpritePosAndPal(type, 94, 29 + (i * 18), i + SWSH_SPRITE_ARR_ID_TYPE);
        }
        else
        {
            SetSpriteInvisibility(i + SWSH_SPRITE_ARR_ID_TYPE, TRUE);
        }

    }
}


static void SetNewMoveTypeIcon(void)
{
    u32 move = sMonSummaryScreen->newMove;
    u8 i = 4;

    if (move == MOVE_NONE)
    {
        SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_TYPE + 4, TRUE);
    }
    else if (sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
    {
        u8 category = gMovesInfo[move].contestCategory;
        SetTypeSpritePosAndPal(NUMBER_OF_MON_TYPES + category, 94 + 8, 29 + (i * 18), SWSH_SPRITE_ARR_ID_TYPE + 4);
        gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_TYPE + 4]].oam.paletteNum = gContestCategoryInfo[category].palette;
    }
    else
    {
        enum Type type = GetMoveType(move);
        type = SummaryScreen_GetDynamicMoveType(&sMonSummaryScreen->currentMon, move, type);
        SetTypeSpritePosAndPal(type, 94 + 8, 29 + (i * 18), SWSH_SPRITE_ARR_ID_TYPE + 4);
    }
}

static void SwapMovesTypeSprites(enum MoveSlot moveIndex1, enum MoveSlot moveIndex2)
{
    struct Sprite *sprite1 = &gSprites[sMonSummaryScreen->spriteIds[moveIndex1 + SWSH_SPRITE_ARR_ID_TYPE]];
    struct Sprite *sprite2 = &gSprites[sMonSummaryScreen->spriteIds[moveIndex2 + SWSH_SPRITE_ARR_ID_TYPE]];

    u8 temp = sprite1->animNum;
    sprite1->animNum = sprite2->animNum;
    sprite2->animNum = temp;

    temp = sprite1->oam.paletteNum;
    sprite1->oam.paletteNum = sprite2->oam.paletteNum;
    sprite2->oam.paletteNum = temp;

    sprite1->animBeginning = TRUE;
    sprite1->animEnded = FALSE;
    sprite2->animBeginning = TRUE;
    sprite2->animEnded = FALSE;
}

static void LoadMonGfx(void)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;

    if (gMain.inBattle)
    {
        HandleLoadSpecialPokePicIsEgg(TRUE,
                                 gMonSpritesGfxPtr->spritesGfx[B_POSITION_OPPONENT_LEFT],
                                 BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species),
                                 summary->pid,
                                 summary->isEgg);
    }
    else
    {
        if (gMonSpritesGfxPtr != NULL)
        {
            HandleLoadSpecialPokePicIsEgg(TRUE,
                                     gMonSpritesGfxPtr->spritesGfx[B_POSITION_OPPONENT_LEFT],
                                     BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species),
                                     summary->pid,
                                     summary->isEgg);
        }
        else
        {
            HandleLoadSpecialPokePicIsEgg(TRUE,
                                     MonSpritesGfxManager_GetSpritePtr(MON_SPR_GFX_MANAGER_A, B_POSITION_OPPONENT_LEFT),
                                     BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species),
                                     summary->pid,
                                     summary->isEgg);
        }
    }
}

static void LoadMonPaletteAndTemplate(void)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;

    LoadSpritePaletteWithTag(GetMonSpritePalFromSpeciesAndPersonalityIsEgg(BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species), summary->isShiny, summary->pid, summary->isEgg), summary->species2);
    SetMultiuseSpriteTemplateToPokemon(summary->species2, B_POSITION_OPPONENT_LEFT);
}

static u8 LoadMonGfxAndSprite(struct Pokemon *mon, s16 *state)
{
    switch (*state)
    {
    default:
        return CreateMonSprite(mon);
    case 0:
        LoadMonGfx();
        (*state)++;
        return 0xFF;
    case 1:
        LoadMonPaletteAndTemplate();
        (*state)++;
        return 0xFF;
    }
}

static void PlayMonCry(void)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    if (!summary->isEgg)
    {
        if (ShouldPlayNormalMonCry(&sMonSummaryScreen->currentMon) == TRUE)
            PlayCry_ByMode(BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species2), 0, CRY_MODE_NORMAL);
        else
            PlayCry_ByMode(BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species2), 0, CRY_MODE_WEAK);
    }
}

static u8 CreateMonSprite(struct Pokemon *unused)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;
    u8 spriteId = CreateSprite(&gMultiuseSpriteTemplate, 202, 76, SUBPRIORITY_MON);

    FreeSpriteOamMatrix(&gSprites[spriteId]);
    gSprites[spriteId].sSpecies = BXPY_SummaryScreen_TransformSpeciesId(sMonSummaryScreen->mode, summary->species2);
    gSprites[spriteId].sDelayAnim = 0;
    gSprites[spriteId].callback = SpriteCB_Pokemon;
    gSprites[spriteId].oam.priority = SPRITE_PRIORITY_2;

    return spriteId;
}

static void SpriteCB_Pokemon(struct Sprite *sprite)
{
    struct PokeSummary *summary = &sMonSummaryScreen->summary;

    if (!gPaletteFade.active && sprite->sDelayAnim != 1)
    {
        sprite->sDontFlip = TRUE;

        if (!sMonSummaryScreen->monAnimPlayed) // only play cry on the first time mon is animated
            PlayMonCry();

        if (BXPY_SummaryScreen_HideSpecies(sMonSummaryScreen->mode))
            sprite->callback = SpriteCallbackDummy;
        else
            PokemonSummaryDoMonAnimation(sprite, sprite->sSpecies, summary->isEgg);

        sMonSummaryScreen->monAnimPlayed = TRUE;
    }
}

#undef sSpecies
#undef sDontFlip
#undef sDelayAnim

// Track and then destroy Task_PokemonSummaryAnimateAfterDelay
// Normally destroys itself but it can be interrupted before the animation starts
void SummaryScreen_SetAnimDelayTaskId_SwSh(u8 taskId)
{
    sAnimDelayTaskId = taskId;
}

static void SummaryScreen_DestroyAnimDelayTask(void)
{
    if (sAnimDelayTaskId != TASK_NONE)
    {
        DestroyTask(sAnimDelayTaskId);
        sAnimDelayTaskId = TASK_NONE;
    }
}

static void StopPokemonAnimations(void)  // A subtle effect, this function stops Pokémon animations when leaving the PSS
{
    u16 i;
    u16 paletteIndex;

    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].animPaused = TRUE;
    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].callback = SpriteCallbackDummy;
    StopPokemonAnimationDelayTask();

    paletteIndex = OBJ_PLTT_ID(gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MON]].oam.paletteNum);

    for (i = 0; i < 16; i++)
    {
        u16 id = i + paletteIndex;
        gPlttBufferUnfaded[id] = gPlttBufferFaded[id];
    }
}


static void CreateMonMarkingsSprite(struct Pokemon *mon)
{
    struct Sprite *sprite = CreateMonMarkingComboSprite(TAG_MON_MARKINGS, TAG_MON_MARKINGS, sMarkings_Pal);

    sMonSummaryScreen->markingsSprite = sprite;
    if (sprite != NULL)
    {
        sMonSummaryScreen->markingComboTilesPtr = (void *) OBJ_VRAM0 + 32 * GetSpriteTileStartByTag(TAG_MON_MARKINGS);
        UpdateMonMarkingTiles(GetMonData(mon, MON_DATA_MARKINGS), sMonSummaryScreen->markingComboTilesPtr);

        sMonSummaryScreen->markingsSprite->x = 137;
        sMonSummaryScreen->markingsSprite->y = 87;
        sMonSummaryScreen->markingsSprite->oam.priority = SPRITE_PRIORITY_1;
        sMonSummaryScreen->markingsSprite->subpriority = SUBPRIORITY_MARKINGS;
        if (sMonSummaryScreen->currPageIndex != PSS_PAGE_INFO)
            sMonSummaryScreen->markingsSprite->invisible = TRUE;
    }
}

static void SetPokerusCuredSprite(void)
{
    struct Pokemon *mon = &sMonSummaryScreen->currentMon;
    if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_POKERUS_CURED] == SPRITE_NONE)
    sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_POKERUS_CURED] = CreateSprite(&sSpriteTemplate_PokerusCuredIcon, 117, 87, SUBPRIORITY_POKERUS);

    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_POKERUS_CURED]].invisible = !ShouldPokemonShowCuredPokerus(mon);
}

static void SetShinySprite(void)
{
    struct Pokemon *mon = &sMonSummaryScreen->currentMon;
    if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_SHINY] == SPRITE_NONE)
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_SHINY] = CreateSprite(&sSpriteTemplate_ShinyIcon, 126, 36, SUBPRIORITY_SHINY);

    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_SHINY]].invisible = !IsMonShiny(mon);
}

bool8 MonHasGigantamaxFactor(struct Pokemon *mon)
{
    return GetMonData(mon, MON_DATA_GIGANTAMAX_FACTOR, NULL);
}

static void CreateGigantamaxSprite(void)
{
    struct Pokemon *mon = &sMonSummaryScreen->currentMon;
    u8 *spriteId = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_GIGANTAMAX];

    if (*spriteId == SPRITE_NONE)
        *spriteId = CreateSprite(&sSpriteTemplate_GigantamaxIcon, 114, 17, SUBPRIORITY_GIGANTAMAX);

    gSprites[*spriteId].invisible = !MonHasGigantamaxFactor(mon);
}

static void SetFriendshipSprite(void)
{
    u8 level = FRIENDSHIP_LEVEL_0;

    if (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_FRIENDSHIP] == SPRITE_NONE)
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_FRIENDSHIP] = CreateSprite(&sSpriteTemplate_FriendshipIcon, 233, 32, SUBPRIORITY_FRIENDSHIP);

    gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_FRIENDSHIP]].invisible = FALSE;

    // don't even think about swapping the order of the conditions here or the compiler will smite you for your arrogance
    // I have no idea why it works that way
    while (level < FRIENDSHIP_LEVEL_MAX && sMonSummaryScreen->summary.friendship >= sFriendshipLevelToThreshold[level + 1])
        level++;

    StartSpriteAnim(&gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_FRIENDSHIP]], level);
}

static void UpdateMonMarkingsSprite(struct Pokemon *mon)
{
    if (sMonSummaryScreen->markingsSprite != NULL && sMonSummaryScreen->markingComboTilesPtr != NULL)
    {
        UpdateMonMarkingTiles(GetMonData(mon, MON_DATA_MARKINGS), sMonSummaryScreen->markingComboTilesPtr);
    }
    else
    {
        CreateMonMarkingsSprite(mon);
    }
}

static bool32 IsCaughtBallCurrent(struct Pokemon *mon)
{
    enum PokeBall ball = GetMonData(mon, MON_DATA_POKEBALL);
    u8 spriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_BALL];

    return spriteId != SPRITE_NONE && gSprites[spriteId].template == &gPokeBalls[ball].spriteTemplate;
}

static void StageCaughtBallSprite(struct Pokemon *mon)
{
    enum PokeBall ball = GetMonData(mon, MON_DATA_POKEBALL);
    u8 spriteId;

    sMonSummaryScreen->stagedBallSpriteId = SPRITE_NONE;
    if (IsCaughtBallCurrent(mon))
    {
        return;
    }

    LoadBallGfx(ball);
    spriteId = CreateSprite(&gPokeBalls[ball].spriteTemplate, 95, 16, SUBPRIORITY_CAUGHT_BALL);
    gSprites[spriteId].callback = SpriteCallbackDummy;
    gSprites[spriteId].oam.priority = SPRITE_PRIORITY_1;
    gSprites[spriteId].invisible = TRUE;
    sMonSummaryScreen->stagedBallSpriteId = spriteId;
}

static void SwapCaughtBallSprite(void)
{
    u8 spriteId = sMonSummaryScreen->stagedBallSpriteId;
    u8 oldSpriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_BALL];

    if (spriteId == SPRITE_NONE)
    {
        return;
    }

    gSprites[spriteId].invisible = FALSE;
    sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_BALL] = spriteId;
    sMonSummaryScreen->stagedBallSpriteId = SPRITE_NONE;
    if (oldSpriteId != SPRITE_NONE)
    {
        DestroySpriteAndFreeResources(&gSprites[oldSpriteId]);
    }
}

static void CreateCaughtBallSprite(struct Pokemon *mon)
{
    StageCaughtBallSprite(mon);
    SwapCaughtBallSprite();
}

static void RefreshInfoPageItemTilemap(void)
{
    LoadPageBg1Map(PSS_PAGE_INFO);
}

static void CreateDynamaxLevelSprites(void)
{
    u8 i;
    u8 level = GetMonData(&sMonSummaryScreen->currentMon, MON_DATA_DYNAMAX_LEVEL);
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_DYNAMAX_LEVEL];
    u8 animFrame;
    s16 xPos;

    DestroyDynamaxLevelSprites();

    if (!SWSH_SUMMARY_SHOW_DYNAMAX_LEVEL)
        return;

    if (level == 0 || level == BLOCK_AI_DYNAMAX)
        return;

    for (i = 0; i < DYNAMAX_LEVEL_SPRITES_COUNT; i++)
    {
        if (i < level)
            animFrame = i + 1;
        else
            animFrame = 0;

        xPos = 62 + (i * 8) + 8;

        spriteIds[i] = CreateSprite(&sSpriteTemplate_DynamaxLevel, xPos, 98, SUBPRIORITY_DYNAMAX_LEVEL);

        if (spriteIds[i] != MAX_SPRITES)
        {
            StartSpriteAnim(&gSprites[spriteIds[i]], animFrame);
        }
    }
}

static void DestroyDynamaxLevelSprites(void)
{
    u8 i;
    for (i = 0; i < DYNAMAX_LEVEL_SPRITES_COUNT; i++)
        DestroySpriteInArray(SWSH_SPRITE_ARR_ID_DYNAMAX_LEVEL + i);
}

#define sHeldItemId data[0]

static enum Item GetShownHeldItem(void)
{
    if (BXPY_SummaryScreen_ItemVisibility(sMonSummaryScreen->mode) != BXPY_ITEM_SHOW_ITEM)
        return ITEM_NONE;

    return sMonSummaryScreen->summary.item;
}

static bool32 IsHeldItemSpriteCurrent(void)
{
    u8 spriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_ITEM];

    if (spriteId == SPRITE_NONE)
    {
        return GetShownHeldItem() == ITEM_NONE;
    }
    return gSprites[spriteId].sHeldItemId == GetShownHeldItem();
}

static void StageHeldItemSprite(void)
{
    enum Item itemId = GetShownHeldItem();
    u16 tag;
    u8 spriteId;

    sMonSummaryScreen->stagedItemSpriteId = SPRITE_NONE;
    sMonSummaryScreen->stagedItemRemove = FALSE;
    if (IsHeldItemSpriteCurrent())
    {
        return;
    }

    if (itemId == ITEM_NONE)
    {
        sMonSummaryScreen->stagedItemRemove = TRUE;
        return;
    }

    tag = (GetSpriteTileStartByTag(TAG_HELD_ITEM_ICON) == TAG_NONE) ? TAG_HELD_ITEM_ICON : TAG_HELD_ITEM_ICON_ALT;
    spriteId = AddItemIconSprite(tag, tag, itemId);

    if (spriteId != MAX_SPRITES)
    {
        gSprites[spriteId].oam.priority = SPRITE_PRIORITY_1;
        gSprites[spriteId].subpriority = SUBPRIORITY_HELD_ITEM;
        gSprites[spriteId].x = 70;
        gSprites[spriteId].y = 112;
        gSprites[spriteId].sHeldItemId = itemId;
        gSprites[spriteId].invisible = TRUE;
        sMonSummaryScreen->stagedItemSpriteId = spriteId;
        sMonSummaryScreen->stagedItemTag = tag;
    }
}

static void SwapHeldItemSprite(void)
{
    u8 spriteId = sMonSummaryScreen->stagedItemSpriteId;
    u8 oldSpriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_ITEM];

    if (sMonSummaryScreen->stagedItemRemove)
    {
        DestroyHeldItemIconSprite();
    }
    else if (spriteId != SPRITE_NONE)
    {
        gSprites[spriteId].invisible = FALSE;
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_ITEM] = spriteId;
        if (oldSpriteId != SPRITE_NONE)
        {
            u16 oldTag = (sMonSummaryScreen->stagedItemTag == TAG_HELD_ITEM_ICON) ? TAG_HELD_ITEM_ICON_ALT : TAG_HELD_ITEM_ICON;

            DestroySprite(&gSprites[oldSpriteId]);
            FreeSpriteTilesByTag(oldTag);
            FreeSpritePaletteByTag(oldTag);
        }
    }
    sMonSummaryScreen->stagedItemSpriteId = SPRITE_NONE;
    sMonSummaryScreen->stagedItemRemove = FALSE;
}

static void CreateHeldItemSprite(void)
{
    StageHeldItemSprite();
    SwapHeldItemSprite();
}

static void DestroyHeldItemIconSprite(void)
{
    u8 spriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_ITEM];

    if (spriteId != SPRITE_NONE)
    {
        FreeSpriteTilesByTag(TAG_HELD_ITEM_ICON);
        FreeSpritePaletteByTag(TAG_HELD_ITEM_ICON);
        FreeSpriteTilesByTag(TAG_HELD_ITEM_ICON_ALT);
        FreeSpritePaletteByTag(TAG_HELD_ITEM_ICON_ALT);
        DestroySprite(&gSprites[spriteId]);
        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_ITEM] = SPRITE_NONE;
    }
}

#undef sHeldItemId

static u32 GetStatusIcon(struct Pokemon *mon)
{
    if (GetMonData(mon, MON_DATA_HP) == 0)
        return STATUS_ICON_FNT;

    u32 statusIcon = GetStatusIconFromStatus(GetMonData(mon, MON_DATA_STATUS));
    if (statusIcon != STATUS_ICON_NONE)
        return statusIcon;
    if (ShouldPokemonShowActivePokerus(mon))
        return STATUS_ICON_PKRS;

    return STATUS_ICON_NONE;
}

static void CreateStatusSprite(void)
{
    u8 *spriteId = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_STATUS];

    if (*spriteId == SPRITE_NONE)
    {
        u32 y = STATUS_ICON_Y;

        if (SWSH_SUMMARY_STATUS_ICON_FADE)
            y += STATUS_ICON_FADE_Y_OFFSET;

        *spriteId = CreateSprite(&gSpriteTemplate_StatusIconsSwSh, STATUS_ICON_X, y, SUBPRIORITY_STATUS);
        gSprites[*spriteId].oam.priority = SPRITE_PRIORITY_1;

        if (SWSH_SUMMARY_STATUS_ICON_FADE)
        {
            gSprites[*spriteId].oam.objMode = ST_OAM_OBJ_BLEND;
        }
    }

    HandleStatusSprite(&sMonSummaryScreen->currentMon);
}

static void HandleStatusSprite(struct Pokemon *mon)
{
    u32 statusIcon = GetStatusIcon(mon);

#if SWSH_SUMMARY_STATUS_ICON_FADE
    ResetStatusIconFade();
#endif
    if (statusIcon != STATUS_ICON_NONE)
    {
        StartSpriteAnim(&gSprites[sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_STATUS]], statusIcon);
        SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_STATUS, FALSE);
    }
    else
    {
        SetSpriteInvisibility(SWSH_SPRITE_ARR_ID_STATUS, TRUE);
    }
}

#if SWSH_SUMMARY_STATUS_ICON_FADE

static void ApplyStatusIconFadeLevel(void)
{
    if (sMonSummaryScreen->statusFadeLevel == sMonSummaryScreen->statusFadeAppliedLevel)
        return;

    SetGpuReg(REG_OFFSET_BLDALPHA,
              BLDALPHA_BLEND(STATUS_ICON_FADE_LEVELS - sMonSummaryScreen->statusFadeLevel,
                             sMonSummaryScreen->statusFadeLevel));
    sMonSummaryScreen->statusFadeAppliedLevel = sMonSummaryScreen->statusFadeLevel;
}

static void ResetStatusIconFade(void)
{
    sMonSummaryScreen->statusFadePhase = STATUS_FADE_SHOW;
    sMonSummaryScreen->statusFadeTimer = 0;
    sMonSummaryScreen->statusFadeLevel = 0;
    sMonSummaryScreen->statusFadeAppliedLevel = STATUS_ICON_FADE_LEVELS + 1;

    if (!sMonSummaryScreen->statusFadeSuspended && !sMonSummaryScreen->statusFadePaused)
        ApplyStatusIconFadeLevel();
}

#if SWSH_SUMMARY_SHOW_CONTEST_PAGES

static void SetStatusIconFadeSuspended(bool32 suspended)
{
    u8 spriteId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_STATUS];

    sMonSummaryScreen->statusFadeSuspended = suspended;

    if (spriteId != SPRITE_NONE && !sMonSummaryScreen->statusFadePaused)
    {
        ResumeStatusIconFade();
    }
}
#endif

static void UpdateStatusIconFade(void)
{
    if (sMonSummaryScreen->statusFadePaused)
        return;

    sMonSummaryScreen->statusFadeTimer++;
    switch (sMonSummaryScreen->statusFadePhase)
    {
    case STATUS_FADE_SHOW:
        if (sMonSummaryScreen->statusFadeTimer >= STATUS_ICON_SHOW_FRAMES)
        {
            sMonSummaryScreen->statusFadeTimer = 0;
            sMonSummaryScreen->statusFadePhase = STATUS_FADE_OUT;
        }
        break;
    case STATUS_FADE_OUT:
        if (sMonSummaryScreen->statusFadeTimer >= STATUS_ICON_FADE_FRAMES)
        {
            sMonSummaryScreen->statusFadeLevel = STATUS_ICON_FADE_LEVELS;
            sMonSummaryScreen->statusFadeTimer = 0;
            sMonSummaryScreen->statusFadePhase = STATUS_FADE_HIDE;
        }
        else
        {
            sMonSummaryScreen->statusFadeLevel = sMonSummaryScreen->statusFadeTimer
                                               * STATUS_ICON_FADE_LEVELS / STATUS_ICON_FADE_FRAMES;
        }
        break;
    case STATUS_FADE_HIDE:
        if (sMonSummaryScreen->statusFadeTimer >= STATUS_ICON_HIDE_FRAMES)
        {
            sMonSummaryScreen->statusFadeTimer = 0;
            sMonSummaryScreen->statusFadePhase = STATUS_FADE_IN;
        }
        break;
    case STATUS_FADE_IN:
        if (sMonSummaryScreen->statusFadeTimer >= STATUS_ICON_FADE_FRAMES)
        {
            sMonSummaryScreen->statusFadeLevel = 0;
            sMonSummaryScreen->statusFadeTimer = 0;
            sMonSummaryScreen->statusFadePhase = STATUS_FADE_SHOW;
        }
        else
        {
            sMonSummaryScreen->statusFadeLevel = STATUS_ICON_FADE_LEVELS
                                               - sMonSummaryScreen->statusFadeTimer
                                               * STATUS_ICON_FADE_LEVELS / STATUS_ICON_FADE_FRAMES;
        }
        break;
    }

    // conditions graphs holds the BLDALPHA, so the icon swaps pops in/out at the halfway point
    if (sMonSummaryScreen->statusFadeSuspended)
    {
        if (sMonSummaryScreen->statusFadeLevel != sMonSummaryScreen->statusFadeAppliedLevel)
        {
            sMonSummaryScreen->statusFadeAppliedLevel = sMonSummaryScreen->statusFadeLevel;
            ResumeStatusIconFade();
        }
        return;
    }
    ApplyStatusIconFadeLevel();
}

#endif // SWSH_SUMMARY_STATUS_ICON_FADE

static void CreateCursorSprite(void)
{
    if (sMonSummaryScreen->currPageIndex == PSS_PAGE_BATTLE_MOVES
        || sMonSummaryScreen->currPageIndex == PSS_PAGE_CONTEST_MOVES)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_Cursor, 8, 35, SUBPRIORITY_MOVE_CURSOR);
        s16 initialY2 = sMonSummaryScreen->firstMoveIndex * 18;
        struct ComfyAnimEasingConfig config = {
            .from = Q_24_8(initialY2),
            .to = Q_24_8(initialY2),
            .durationFrames = 1,
            .easingFunc = ComfyAnimEasing_EaseOutCubic,
        };

        if (sMonSummaryScreen->cursorAnimId == INVALID_COMFY_ANIM)
            sMonSummaryScreen->cursorAnimId = CreateComfyAnim_Easing(&config);
        else
            InitComfyAnim_Easing(&config, &gComfyAnims[sMonSummaryScreen->cursorAnimId]);

        StartCursorBob(spriteId, &sMonSummaryScreen->cursorBobAnimId);

        sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_CURSOR] = spriteId;
        gSprites[spriteId].y2 = initialY2;
        gSprites[spriteId].callback = SpriteCB_Cursor;
    }
}

static void DestroyCursorSprite(void)
{
    DestroySpriteInArray(SWSH_SPRITE_ARR_ID_MOVE_CURSOR);
}

static void SpriteCB_Cursor(struct Sprite *sprite)
{
    s32 targetY = Q_24_8(sMonSummaryScreen->firstMoveIndex * 18);
    struct ComfyAnim *anim;

    if (sMonSummaryScreen->cursorAnimId == INVALID_COMFY_ANIM)
        return;

    anim = &gComfyAnims[sMonSummaryScreen->cursorAnimId];

    if (anim->config.data.easing.to != targetY)
        InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
            .from = anim->position,
            .to = targetY,
            .durationFrames = 6,
            .easingFunc = ComfyAnimEasing_EaseOutCubic,
        }, anim);

    sprite->y2 = ReadComfyAnimValueSmooth(anim);
    UpdateCursorBob(sprite, sMonSummaryScreen->cursorBobAnimId);
}

static void LiftMoveSlot(u8 slot)
{
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
    s16 liftedY = 36 + slot * 18 - 8;
    u8 typeIconId = sMonSummaryScreen->spriteIds[slot + SWSH_SPRITE_ARR_ID_TYPE];
    u8 cursorId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_CURSOR];
    struct ComfyAnimEasingConfig config = {
        .from = Q_24_8(liftedY),
        .to = Q_24_8(liftedY),
        .durationFrames = 1,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    };
    u8 i;

    for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
    {
        if (spriteIds[i] != SPRITE_NONE)
        {
            struct Sprite *sprite = &gSprites[spriteIds[i]];
            sprite->x += 4;
            sprite->y = liftedY;
            sprite->subpriority = SUBPRIORITY_LIFTED_MOVE_SLOT;
        }
    }

    if (typeIconId != SPRITE_NONE)
    {
        struct Sprite *typeSprite = &gSprites[typeIconId];
        typeSprite->x += 4;
        typeSprite->y = liftedY;
        typeSprite->subpriority = SUBPRIORITY_LIFTED_TYPE_ICON;
    }

    if (cursorId != SPRITE_NONE)
        gSprites[cursorId].invisible = TRUE;

    if (sMonSummaryScreen->heldMoveSlotAnimId == INVALID_COMFY_ANIM)
        sMonSummaryScreen->heldMoveSlotAnimId = CreateComfyAnim_Easing(&config);
    else
        InitComfyAnim_Easing(&config, &gComfyAnims[sMonSummaryScreen->heldMoveSlotAnimId]);
}

static void DropMoveSlot(u8 targetSlot)
{
    u8 slot = sMonSummaryScreen->heldMoveSlot;
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
    u8 typeIconId = sMonSummaryScreen->spriteIds[slot + SWSH_SPRITE_ARR_ID_TYPE];
    u8 i;

    for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
    {
        if (spriteIds[i] != SPRITE_NONE)
        {
            struct Sprite *sprite = &gSprites[spriteIds[i]];
            sprite->x -= 4;
            sprite->y = 36 + targetSlot * 18;
            sprite->subpriority = SUBPRIORITY_MOVE_SLOT;
        }
    }

    if (typeIconId != SPRITE_NONE)
    {
        struct Sprite *typeSprite = &gSprites[typeIconId];
        typeSprite->x -= 4;
        typeSprite->y = 36 + slot * 18;
        typeSprite->subpriority = SUBPRIORITY_TYPE_ICON;
    }

    sMonSummaryScreen->heldMoveSlot = MOVE_SLOT_COUNT;
}

static void SetMoveSlotSpritesRow(u8 slot, u8 row)
{
    u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
    u8 i;

    for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
    {
        if (spriteIds[i] != SPRITE_NONE)
            gSprites[spriteIds[i]].y = 36 + row * 18;
    }
}

static void SwapMoveSlotSpriteIds(u8 slotA, u8 slotB)
{
    u8 *spriteIdsA = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slotA * MOVE_SLOT_SPRITES_COUNT)];
    u8 *spriteIdsB = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slotB * MOVE_SLOT_SPRITES_COUNT)];
    u8 i;

    for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
    {
        u8 temp = spriteIdsA[i];
        spriteIdsA[i] = spriteIdsB[i];
        spriteIdsB[i] = temp;
    }
}

static void SnapCursorToSlot(void)
{
    u8 cursorId = sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_CURSOR];
    s16 y2 = sMonSummaryScreen->firstMoveIndex * 18;

    if (sMonSummaryScreen->cursorAnimId != INVALID_COMFY_ANIM)
        InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
            .from = Q_24_8(y2),
            .to = Q_24_8(y2),
            .durationFrames = 1,
            .easingFunc = ComfyAnimEasing_EaseOutCubic,
        }, &gComfyAnims[sMonSummaryScreen->cursorAnimId]);

    if (cursorId != SPRITE_NONE)
    {
        gSprites[cursorId].y2 = y2;
        gSprites[cursorId].invisible = FALSE;
    }
}

static void AnimateLiftedSlotToTarget(void)
{
    struct ComfyAnim *anim;
    s16 targetY = 36 + sMonSummaryScreen->secondMoveIndex * 18 - 8;

    if (sMonSummaryScreen->heldMoveSlotAnimId == INVALID_COMFY_ANIM)
        return;

    anim = &gComfyAnims[sMonSummaryScreen->heldMoveSlotAnimId];
    InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = anim->position,
        .to = Q_24_8(targetY),
        .durationFrames = 12,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    }, anim);
}

static void CreateMoveSlotSprites(void)
{
    u8 slot, i;
    u8 spriteId;

    for (slot = 0; slot < MOVE_SLOT_COUNT; slot++)
    {
        u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
        s16 y = 36 + (slot * 18);
        s16 xOffset = (slot == 4) ? 8 : 0;

        for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
        {
            s16 x = 24 + (i * 32) + xOffset;
            spriteId = CreateSprite(&sMoveSlotSpriteTemplates[slot], x, y, SUBPRIORITY_MOVE_SLOT);
            spriteIds[i] = spriteId;
            StartSpriteAnim(&gSprites[spriteId], sMoveSlotAnims[i]);
            SetSpriteSheetFrameTileNum(&gSprites[spriteId]);
        }
        u8 nameIds[3] = { spriteIds[0], spriteIds[1], spriteIds[2] };
        SetupSpritesForTextPrinting(nameIds, NULL, 3, 1);
        u8 ppIds[1] = { spriteIds[4] };
        SetupSpritesForTextPrinting(ppIds, NULL, 1, 1);
    }
    UpdateMoveSlotVisibility();
    UpdateMoveSlotPalette();

    for (slot = 0; slot < MAX_MON_MOVES; slot++)
        PrintMoveNameAndPP(slot);
    if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
        PrintNewMoveDetailsOrCancelText();
}

static void DestroyMoveSlotSprites(void)
{
    u8 i;
    for (i = 0; i < MOVE_SLOT_SPRITES_COUNT * MOVE_SLOT_COUNT; i++)
        DestroySpriteInArray(SWSH_SPRITE_ARR_ID_MOVE_SLOT + i);
}

static void UpdateMoveSlotVisibility(void)
{
    u8 slot, i;

    for (slot = 0; slot < MOVE_SLOT_COUNT; slot++)
    {
        u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
        bool8 visible = (slot < MAX_MON_MOVES)
            ? (sMonSummaryScreen->summary.moves[slot] != MOVE_NONE)
            : (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE);

        for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
        {
            if (spriteIds[i] != SPRITE_NONE)
                gSprites[spriteIds[i]].invisible = !visible;
        }
    }
}

static void UpdateMoveSlotPalette(void)
{
    u8 slot, i;
    u8 mainPalSlot = IndexOfSpritePaletteTag(TAG_MOVE_SLOT_MAIN);
    u8 focusPalSlot = IndexOfSpritePaletteTag(TAG_MOVE_SLOT_FOCUS);
    bool8 cursorActive = (sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_CURSOR] != SPRITE_NONE);
    bool8 switchModeActive = (sMonSummaryScreen->heldMoveSlot != MOVE_SLOT_COUNT);

    for (slot = 0; slot < MOVE_SLOT_COUNT; slot++)
    {
        u8 *spriteIds = &sMonSummaryScreen->spriteIds[SWSH_SPRITE_ARR_ID_MOVE_SLOT + (slot * MOVE_SLOT_SPRITES_COUNT)];
        bool8 isHighlighted;

        if (switchModeActive)
            isHighlighted = (slot == sMonSummaryScreen->secondMoveIndex && slot != sMonSummaryScreen->heldMoveSlot);
        else
            isHighlighted = (cursorActive && slot == sMonSummaryScreen->firstMoveIndex);

        u8 paletteNum = isHighlighted ? focusPalSlot : mainPalSlot;

        for (i = 0; i < MOVE_SLOT_SPRITES_COUNT; i++)
        {
            if (spriteIds[i] != SPRITE_NONE)
                gSprites[spriteIds[i]].oam.paletteNum = paletteNum;
        }
    }
}

static inline bool32 ShouldShowMoveRelearner(void)
{
    return (P_SUMMARY_SCREEN_MOVE_RELEARNER
         && !sMonSummaryScreen->lockMovesFlag
         && sMonSummaryScreen->mode != SUMMARY_MODE_BOX_CURSOR
         && sMonSummaryScreen->hasRelearnableMoves
         && !InBattleFactory()
         && !InSlateportBattleTent());
}

static inline bool32 ShouldShowRename(void)
{
    return (P_SUMMARY_SCREEN_RENAME
         && !sMonSummaryScreen->lockMovesFlag
         && !sMonSummaryScreen->summary.isEgg
         && sMonSummaryScreen->mode != SUMMARY_MODE_BOX_CURSOR
         && !InBattleFactory()
         && !InSlateportBattleTent()
         && GetPlayerIDAsU32() == sMonSummaryScreen->summary.OTID);
}

static const u8 *GetPagePromptText(u8 page)
{
    switch (page)
    {
    case PSS_PAGE_INFO:
        if (ShouldShowRename())
        {
            return COMPOUND_STRING("{START_BUTTON} Rename");
        }
        return COMPOUND_STRING("{B_BUTTON} Cancel");
    case PSS_PAGE_SKILLS:
        return SWSH_SUMMARY_SHOW_IV_EV ? GetSkillsPromptText(SKILL_STATE_STATS) : NULL;
    case PSS_PAGE_BATTLE_MOVES:
    case PSS_PAGE_CONTEST_MOVES:
        if (sMonSummaryScreen->mode == SUMMARY_MODE_SELECT_MOVE)
        {
            return NULL;
        }
        if (ShouldShowMoveRelearner())
        {
            return COMPOUND_STRING("{START_BUTTON} Relearn{CLEAR 7}{A_BUTTON} Info");
        }
        return COMPOUND_STRING("{A_BUTTON} Info");
    default:
        return NULL;
    }
}

// The bar is static BG2, so the prompt changes instantly and never fades
static bool32 IsBarPromptCurrent(const u8 *text)
{
    return sMonSummaryScreen->promptCached && sMonSummaryScreen->promptText == text;
}

static void PrintBarPrompt(const u8 *text)
{
    if (IsBarPromptCurrent(text))
    {
        return;
    }
    sMonSummaryScreen->promptText = text;
    sMonSummaryScreen->promptCached = TRUE;
    FillWindowPixelBuffer(PSS_LABEL_WINDOW_PROMPT, BAR_FILL);
    if (text != NULL)
    {
        PrintRightAlignedPrompt(PSS_LABEL_WINDOW_PROMPT, text, WIN_PROMPT_W * TILE_WIDTH - 4, COLORID_BAR);
    }
    SummaryCopyWindowToVram(PSS_LABEL_WINDOW_PROMPT, COPYWIN_GFX);
}

static void PrintPagePrompt(u8 page)
{
    PrintBarPrompt(GetPagePromptText(page));
}

static void CB2_ReturnToSummaryScreenFromNamingScreen(void)
{
    SetBoxMonData(GetSelectedBoxMonFromPcOrParty(), MON_DATA_NICKNAME, gStringVar2);
    ShowPokemonSummaryScreen(SUMMARY_MODE_NORMAL, gParties[B_TRAINER_PLAYER], gSpecialVar_0x8004, gPartiesCount[B_TRAINER_PLAYER] - 1, gInitialSummaryScreenCallback);
}

static void CB2_PssChangePokemonNickname(void)
{
    ChangePokemonNicknameWithCallback(CB2_ReturnToSummaryScreenFromNamingScreen);
}

#endif