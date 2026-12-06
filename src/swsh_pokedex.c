#include "global.h"
#include "battle_main.h"
#include "bg.h"
#include "comfy_anim.h"
#include "decompress.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "overworld.h"
#include "palette.h"
#include "pokedex.h"
#include "pokedex_common.h"
#include "region_map.h"
#include "roamer.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "swsh_graphics.h"
#include "swsh_utils.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trig.h"
#include "wild_encounter.h"
#include "window.h"
#include "constants/flags.h"
#include "constants/map_groups.h"
#include "constants/region_map_sections.h"
#include "constants/rgb.h"
#include "constants/vars.h"
#include "swsh_pokedex.h"

#define BG3_SLIDE_DISTANCE      100
#define BG3_SLIDE_EASE_DIV      4

#define BLEND_MAX               16
#define BLEND_STEP              3
#define LIST_FADE_STEP          4

#define GFX_CHAR_BASE               2
#define HABITAT_CHAR_BASE           1
#define TEXT_CHAR_BASE              0

#define SLIDE_TILEMAP_BASE          28
#define HABITAT_TILEMAP_BASE        26
#define PROMPT_TILEMAP_BASE         30
#define PAGE_TEXT_TILEMAP_BASE      31
#define PAGE_GFX_TILEMAP_BASE       27

#define TILEMAP_TILE_WIDTH      32
#define PROMPT_BAR_TILE_HEIGHT  2
#define PROMPT_BAR_TILE_Y       (DISPLAY_TILE_HEIGHT - PROMPT_BAR_TILE_HEIGHT)

#define DEX_TEXT_PAL_NUM        1
#define HABITAT_POPUP_PAL_NUM   2
#define HABITAT_MAP_PAL_NUM     7
#define DEX_PAL_BANK_COUNT      3
#define LIST_TOP_BAR_TEXT_Y     4
#define PROMPT_TEXT_Y           0
#define DEX_COUNT_DIGITS        4

#define WIN_LIST_WIDTH                  16
#define WIN_LIST_HEIGHT                 14
#define WIN_LIST_SORT_TYPE_WIDTH        12
#define WIN_LIST_SORT_TYPE_HEIGHT       3
#define WIN_LIST_CAUGHT_SEEN_NUM_WIDTH  9
#define WIN_LIST_CAUGHT_SEEN_NUM_HEIGHT 3
#define WIN_LIST_REGION_WIDTH           5
#define WIN_LIST_REGION_HEIGHT          3

#define WIN_ENTRY_HEADER_WIDTH          19
#define WIN_ENTRY_HEADER_HEIGHT         3
#define WIN_ENTRY_CATEGORY_WIDTH        15
#define WIN_ENTRY_CATEGORY_HEIGHT       2
#define WIN_ENTRY_DESCRIPTION_WIDTH     26
#define WIN_ENTRY_DESCRIPTION_HEIGHT    9
#define WIN_ENTRY_STATS_WIDTH           17
#define WIN_ENTRY_STATS_HEIGHT          4

#define WIN_HABITAT_UNKNOWN_WIDTH       12
#define WIN_HABITAT_UNKNOWN_HEIGHT      3
#define WIN_HABITAT_POPUP_WIDTH         14
#define WIN_HABITAT_POPUP_HEIGHT        6

#define WIN_PROMPT_WIDTH                28
#define WIN_PROMPT_HEIGHT               2

#define WIN_SORT_MENU_WIDTH             7
#define WIN_SORT_MENU_HEIGHT            10
#define WIN_SORT_MENU_FRAME_TILES       9

#define WIN_BASE_BLOCK_AFTER(prev)  (WIN_##prev##_BASE_BLOCK + WIN_##prev##_WIDTH * WIN_##prev##_HEIGHT)

enum
{
    WIN_LIST_BASE_BLOCK                 = 1,
    WIN_LIST_SORT_TYPE_BASE_BLOCK       = WIN_BASE_BLOCK_AFTER(LIST),
    WIN_LIST_CAUGHT_SEEN_NUM_BASE_BLOCK = WIN_BASE_BLOCK_AFTER(LIST_SORT_TYPE),
    WIN_LIST_REGION_BASE_BLOCK          = WIN_BASE_BLOCK_AFTER(LIST_CAUGHT_SEEN_NUM),
    WIN_ENTRY_HEADER_BASE_BLOCK         = WIN_LIST_BASE_BLOCK,
    WIN_ENTRY_CATEGORY_BASE_BLOCK       = WIN_BASE_BLOCK_AFTER(ENTRY_HEADER),
    WIN_ENTRY_DESCRIPTION_BASE_BLOCK    = WIN_BASE_BLOCK_AFTER(ENTRY_CATEGORY),
    WIN_ENTRY_STATS_BASE_BLOCK          = WIN_BASE_BLOCK_AFTER(ENTRY_DESCRIPTION),
    WIN_HABITAT_UNKNOWN_BASE_BLOCK      = WIN_LIST_BASE_BLOCK,
    WIN_HABITAT_POPUP_BASE_BLOCK        = WIN_BASE_BLOCK_AFTER(HABITAT_UNKNOWN),
    WIN_PROMPT_BASE_BLOCK               = max(max(WIN_BASE_BLOCK_AFTER(LIST_REGION), WIN_BASE_BLOCK_AFTER(ENTRY_STATS)),
                                              WIN_BASE_BLOCK_AFTER(HABITAT_POPUP)),
    WIN_SORT_MENU_BASE_BLOCK            = WIN_BASE_BLOCK_AFTER(LIST_REGION),
    WIN_SORT_MENU_FRAME_BASE_TILE       = WIN_BASE_BLOCK_AFTER(SORT_MENU),
};

STATIC_ASSERT(WIN_SORT_MENU_FRAME_BASE_TILE + WIN_SORT_MENU_FRAME_TILES <= WIN_PROMPT_BASE_BLOCK, SortMenuOverlapsPrompt);

#define BALL_WIDTH              8
#define BALL_HEIGHT             16
#define BALL_TILE_COUNT         2
#define CAUGHT_BALL_X           0
#define SEEN_BALL_X             40
#define CAUGHT_NUM_X            11
#define SEEN_NUM_X              51
#define COUNT_NUM_SPAN          20

#define LIST_ROWS_SHOWN         7
#define LIST_ROW_HEIGHT         16
#define LIST_ROWS_PER_PRINT     2
#define LIST_SHIFT_UP           0
#define LIST_SHIFT_DOWN         1
#define DEX_SMALL_FONT_Y        1
#define LIST_INDEX_X            4
#define LIST_NAME_X             54
#define LIST_NAME_FIT_WIDTH     60
#define LIST_BALL_X             116
#define DEX_NUM_DIGITS          4

#define ENTRY_TEXT_Y            6
#define ENTRY_INDEX_X           6
#define ENTRY_NAME_X            56
#define ENTRY_NAME_FIT_WIDTH    64
#define ENTRY_BALL_X            140
#define ENTRY_BALL_Y            6
#define ENTRY_CATEGORY_Y        1
#define ENTRY_STATS_ROW_Y       19
#define ENTRY_HEIGHT_X          33
#define ENTRY_HEIGHT_SPAN       29
#define ENTRY_WEIGHT_X          91
#define ENTRY_WEIGHT_SPAN       42
#define ENTRY_FEET_DIGITS       3
#define ENTRY_INCHES_DIGITS     2
#define ENTRY_POUNDS_DIGITS     4
#define ENTRY_DESC_Y            5
#define ENTRY_DESC_LINE_SPACING 2

#define TAG_DEX_SPRITE_PAL      55400
#define TAG_DEX_CURSOR          55401
#define TAG_DEX_HOVER_BAR       55402
#define TAG_DEX_SCROLL_THUMB    55403
#define TAG_DEX_TYPE_ICONS      55404
#define TAG_DEX_HABITAT_MARKER  55405
#define TAG_DEX_HABITAT_CURSOR  55406
#define TAG_DEX_HABITAT_DOT     55407
#define TAG_DEX_ARROWS          55408
#define TAG_DEX_FORM_ICONS      55409

#define LIST_TOP_Y              (sWindowTemplates[WIN_LIST].tilemapTop * TILE_HEIGHT)
#define LIST_ROW_CENTER_Y(row)  (LIST_TOP_Y + LIST_ROW_HEIGHT / 2 + LIST_ROW_HEIGHT * (row))
#define LIST_SPRITE_PRIORITY    2
#define MON_SPRITE_PRIORITY     1
#define SUBPRIORITY_CURSOR      0
#define SUBPRIORITY_HOVER_BAR   (SUBPRIORITY_CURSOR + 1)
#define SUBPRIORITY_THUMB       (SUBPRIORITY_HOVER_BAR + 1)
#define SUBPRIORITY_MON         (SUBPRIORITY_THUMB + 1)

#define CURSOR_X                97
#define CURSOR_SIZE             16
#define HOVER_BAR_X             167
#define HOVER_BAR_PIECES        4
#define HOVER_BAR_PIECE_WIDTH   32
#define HOVER_BAR_PIECE_HEIGHT  16
#define HOVER_BAR_PIECE_TILES   ((HOVER_BAR_PIECE_WIDTH * HOVER_BAR_PIECE_HEIGHT) / (TILE_WIDTH * TILE_HEIGHT))
#define HOVER_BAR_PIECE_X(i)    ((i) * HOVER_BAR_PIECE_WIDTH - HOVER_BAR_PIECE_WIDTH * HOVER_BAR_PIECES / 2)

#define MON_X                   48
#define MON_LIST_Y              72
#define MON_ENTRY_Y             40
#define MON_HABITAT_SLIDE_X     40
#define MON_DEFAULT_PERSONALITY 0xFF
#define MON_FEMALE_PERSONALITY  0
#define MON_SHIELD_RIGHT        (CURSOR_X - CURSOR_SIZE / 2)

#define SCROLL_THUMB_X          236
#define SCROLL_THUMB_WIDTH      8
#define SCROLL_THUMB_HEIGHT     32
#define SCROLL_THUMB_SEGMENTS   4
#define SCROLL_THUMB_MIN_LEN    8
#define SCROLL_TRACK_LEN        (WIN_LIST_HEIGHT * TILE_HEIGHT)

#define TYPE_ICON_X             152
#define TYPE_ICON_X_STEP        40
#define TYPE_ICON_Y             49
#define TYPE_ICON_COUNT         2
#define TYPE_ICON_PRIORITY      1
#define TYPE_ICON_WIDTH         32
#define TYPE_ICON_HEIGHT        16
#define TYPE_ICON_TILES         ((TYPE_ICON_WIDTH * TYPE_ICON_HEIGHT) / (TILE_WIDTH * TILE_HEIGHT))
#define TYPE_ICON_PAL_SLOT      13
#define TYPE_ICON_PAL_COUNT     3
#define SUBPRIORITY_TYPE_ICON   SUBPRIORITY_MON

#define FORM_ICON_X             208
#define FORM_ICON_Y             14
#define FORM_ICON_PRIORITY      1
#define ENTRY_PERSIST_FORM_ICON (1 << TYPE_ICON_COUNT)
#define FORM_ICON_WIDTH         16
#define FORM_ICON_HEIGHT        16
#define FORM_ICON_TILES         ((FORM_ICON_WIDTH * FORM_ICON_HEIGHT) / (TILE_WIDTH * TILE_HEIGHT))
#define SUBPRIORITY_FORM_ICON   SUBPRIORITY_TYPE_ICON

#define ARROW_PRIORITY          1
#define ARROW_TILES             2
#define ARROW_NUDGE_FRAMES      3
#define ARROW_NUDGE_STEPS       3
#define SUBPRIORITY_ARROW       (SUBPRIORITY_MON - 1)

#define HABITAT_MARKER_SIZE         16
#define HABITAT_MARKER_PRIORITY     2
#define SUBPRIORITY_HABITAT_MARKER  (SUBPRIORITY_MON + 1)
#define HABITAT_GRID_TILE_X         1
#define HABITAT_GRID_TILE_Y         2
#define HABITAT_MAP_TILE_SHIFT_Y    1
#define HABITAT_GRID_WIDTH          28 // region_map.c MAP_WIDTH
#define HABITAT_GRID_HEIGHT         15 // region_map.c MAP_HEIGHT
#define HABITAT_CELL_CENTER_X(gx)   (((gx) + HABITAT_GRID_TILE_X) * TILE_WIDTH + TILE_WIDTH / 2)
#define HABITAT_CELL_CENTER_Y(gy)   (((gy) + HABITAT_GRID_TILE_Y) * TILE_HEIGHT + TILE_HEIGHT / 2)

#define HABITAT_GLOW_PAL_NUM        10
#define HABITAT_GLOW_TILE_COUNT     48
#define HABITAT_GLOW_BASE_TILE      ((HABITAT_TILEMAP_BASE * BG_SCREEN_SIZE - GFX_CHAR_BASE * BG_CHAR_SIZE) / TILE_SIZE_4BPP - HABITAT_GLOW_TILE_COUNT)
#define HABITAT_GLOW_CYCLE_FRAMES   96 // vanilla 64
#define HABITAT_GLOW_PULSE_MASK     0x7F
#define HABITAT_GLOW_HI_OFFSET      64
#define HABITAT_GLOW_SINE_SHIFT     4
#define HABITAT_GLOW_FULL           0xFFFF

#define GLOW_EDGE_R     (1 << 0)
#define GLOW_EDGE_L     (1 << 1)
#define GLOW_EDGE_B     (1 << 2)
#define GLOW_EDGE_T     (1 << 3)
#define GLOW_CORNER_TL  (1 << 4)
#define GLOW_CORNER_BL  (1 << 5)
#define GLOW_CORNER_TR  (1 << 6)
#define GLOW_CORNER_BR  (1 << 7)

#define HABITAT_CURSOR_SIZE                 16
#define HABITAT_CURSOR_PRIORITY             0
#define HABITAT_CURSOR_BOB_RANGE            3
#define HABITAT_CURSOR_BOB_FRAMES           6
#define HABITAT_CURSOR_OFFSET_X             4
#define HABITAT_CURSOR_OFFSET_Y             -6
#define HABITAT_CURSOR_FIRST_STEP_FRAMES    8
#define HABITAT_CURSOR_MOVE_FRAMES          4

#define HABITAT_POPUP_HIDDEN_Y          (WIN_HABITAT_POPUP_HEIGHT * TILE_HEIGHT)
#define HABITAT_POPUP_RIGHT_X           128
#define HABITAT_POPUP_PERSISTENT        (SWSH_DEX_ENCOUNTER_INFO_ALWAYS_ON && !SWSH_DEX_ENCOUNTER_TYPE_ACTIVE_ONLY)
#define HABITAT_POPUP_SLIDE_FRAMES      8
#define HABITAT_POPUP_NAME_X            TILE_WIDTH
#define HABITAT_POPUP_NAME_Y            TILE_HEIGHT
#define HABITAT_POPUP_NAME_WIDTH        (12 * TILE_WIDTH)

#define HABITAT_ICON_SIZE                   16
#define HABITAT_ICON_VISIBLE                15
#define HABITAT_ICON_GAP                    3
#define HABITAT_ICON_PITCH                  (HABITAT_ICON_VISIBLE + HABITAT_ICON_GAP)
#define HABITAT_ICON_X(i, n)                ((WIN_HABITAT_POPUP_WIDTH * TILE_WIDTH + HABITAT_ICON_GAP - HABITAT_ICON_PITCH * (n)) / 2 + HABITAT_ICON_PITCH * (i))
#define HABITAT_ICON_Y                      24
#define HABITAT_ENCOUNTER_TYPE_ICONS_WIDTH  (HABITAT_ICON_SIZE * HABITAT_ENCOUNTER_TYPE_COUNT)
#define HABITAT_TIME_ICONS_WIDTH            (HABITAT_ICON_SIZE * TIMES_OF_DAY_COUNT)

#define HABITAT_UNKNOWN_TEXT_Y  4

#define SORT_MENU_TEXT_X            6
#define SORT_MENU_TEXT_Y            1
#define SORT_MENU_ROW_HEIGHT        16
#define SORT_MENU_SPRITE_PRIORITY   0
#define SORT_MENU_ROW_CENTER_Y(row) (sWindowTemplates[WIN_SORT_MENU].tilemapTop * TILE_HEIGHT + SORT_MENU_ROW_HEIGHT / 2 + SORT_MENU_ROW_HEIGHT * (row))
#define SORT_MENU_CURSOR_X          ((sWindowTemplates[WIN_SORT_MENU].tilemapLeft * TILE_WIDTH + SORT_MENU_TEXT_X) \
                                        - ((sWindowTemplates[WIN_LIST].tilemapLeft * TILE_WIDTH + LIST_INDEX_X) - CURSOR_X))

#define SLIDE_FRAMES            8
#define SLIDE_FRAMES_HELD       1
#define SLIDE_FRAMES_INTERRUPT  2

enum DexPage
{
    DEX_PAGE_LIST,
    DEX_PAGE_ENTRY,
    DEX_PAGE_HABITAT,
};

enum DexArrow
{
    DEX_ARROW_UP,
    DEX_ARROW_DOWN,
    DEX_ARROW_LEFT,
    DEX_ARROW_RIGHT,
    DEX_ARROW_COUNT,
};

enum DexFormIcon
{
    DEX_FORM_ICON_FEMALE,
    DEX_FORM_ICON_MALE,
    DEX_FORM_ICON_MEGA,
    DEX_FORM_ICON_DYNAMAX,
    DEX_FORM_ICON_TERA,
    DEX_FORM_ICON_ALPHA,
    DEX_FORM_ICON_OMEGA,
    DEX_FORM_ICON_COUNT,
    DEX_FORM_ICON_NONE = DEX_FORM_ICON_COUNT,
};

enum EntryPrintStep
{
    ENTRY_PRINT_HEADER,
    ENTRY_PRINT_STATS,
    ENTRY_PRINT_DESCRIPTION,
};

enum HabitatPrintStep
{
    HABITAT_PRINT_UNKNOWN,
    HABITAT_PRINT_STEP_COUNT,
};

enum DexWindow
{
    WIN_LIST,
    WIN_LIST_SORT_TYPE,
    WIN_LIST_CAUGHT_SEEN_NUM,
    WIN_LIST_REGION,
    WIN_ENTRY_HEADER,
    WIN_ENTRY_CATEGORY,
    WIN_ENTRY_DESCRIPTION,
    WIN_ENTRY_STATS,
    WIN_HABITAT_UNKNOWN,
    WIN_HABITAT_POPUP,
    WIN_PROMPT,
    WIN_SORT_MENU,
    WIN_COUNT,
};

enum DexBall
{
    BALL_CAUGHT_COLOR,
    BALL_CAUGHT_NORMAL,
    BALL_CAUGHT_HOVER,
    BALL_SEEN_NORMAL,
    BALL_SEEN_HOVER,
};

enum DexTextColor
{
    COLORID_LIST_SORT_TYPE,
    COLORID_LIST_COUNT_NUM,
    COLORID_LIST_REGION,
    COLORID_LIST_UNSEEN,
    COLORID_LIST_NORMAL,
    COLORID_LIST_HOVER_INDEX,
    COLORID_LIST_HOVER_NAME,
    COLORID_ENTRY_MAIN,
    COLORID_ENTRY_LABEL,
    COLORID_HABITAT_UNKNOWN,
    COLORID_HABITAT_LOCATION,
    COLORID_ENTRY_INDEX = COLORID_LIST_HOVER_INDEX,
    COLORID_ENTRY_NAME = COLORID_LIST_HOVER_NAME,
    COLORID_PROMPT = COLORID_LIST_HOVER_NAME,
    COLORID_MENU_TEXT = COLORID_ENTRY_MAIN,
};

enum HabitatEncounterType
{
    HABITAT_ENCOUNTER_TYPE_WALK,
    HABITAT_ENCOUNTER_TYPE_SURF,
    HABITAT_ENCOUNTER_TYPE_FISH,
    HABITAT_ENCOUNTER_TYPE_DIVE,
    HABITAT_ENCOUNTER_TYPE_ROCK_SMASH,
    HABITAT_ENCOUNTER_TYPE_COUNT,
};

#define HABITAT_FLAG_WALK           (1 << HABITAT_ENCOUNTER_TYPE_WALK)
#define HABITAT_FLAG_SURF           (1 << HABITAT_ENCOUNTER_TYPE_SURF)
#define HABITAT_FLAG_FISH           (1 << HABITAT_ENCOUNTER_TYPE_FISH)
#define HABITAT_FLAG_DIVE           (1 << HABITAT_ENCOUNTER_TYPE_DIVE)
#define HABITAT_FLAG_ROCK_SMASH     (1 << HABITAT_ENCOUNTER_TYPE_ROCK_SMASH)
#define HABITAT_FLAG_ROUTE          (1 << HABITAT_ENCOUNTER_TYPE_COUNT)
#define HABITAT_FLAG_LANDMARK       (1 << (HABITAT_ENCOUNTER_TYPE_COUNT + 1))

#define HABITAT_TIMES_ALL           ((1 << TIMES_OF_DAY_COUNT) - 1)

enum HabitatView
{
    HABITAT_VIEW_ROUTES,
    HABITAT_VIEW_LANDMARKS,
};

enum HabitatMode
{
    HABITAT_MODE_TYPES,
    HABITAT_MODE_TIMES,
};

enum HabitatStep
{
    HABITAT_STEP_IDLE,
    HABITAT_STEP_BUILD,
    HABITAT_STEP_WAIT_PAGE,
    HABITAT_STEP_MARKERS,
    HABITAT_STEP_CURSOR,
    HABITAT_STEP_READY,
};

struct HabitatMarker
{
    u16 sumX;
    u16 sumY;
    u16 cellCount;
    u8 mapSec;
    u8 spriteId;
    u8 anchorX;
    u8 anchorY;
};

struct SwShPokedex
{
    u16 bg0TilemapBuffer[BG_SCREEN_SIZE / 2];
    u16 bg1TilemapBuffer[BG_SCREEN_SIZE / 2];
    u16 bg2TilemapBuffer[BG_SCREEN_SIZE / 2];
    u16 bg3TilemapBuffer[2][BG_SCREEN_SIZE / 2];
    s16 bg3X;
    u8 page;
    u8 bg1Alpha;
    u8 bg1Page;
    bool8 bg1Stale;
    bool8 entryInPlace;
    bool8 entryKeepStatic;
    u8 entryPersistMask;
    bool8 listStale;
    u8 bg1PrintStep;
    u8 spriteAlpha;
    u8 monAlpha;
    bool8 monStale;
    bool8 monAnimPending;
    u8 bg2Page;
    u8 bg2Alpha;
    u8 bg3White;
    bool8 bg3Habitat;
    u16 listNatNum[NATIONAL_DEX_COUNT];
    u16 listCount;
    u16 listCursor;
    u16 listScroll;
    u16 formSpecies;
    u8 formIndices[NATIONAL_DEX_COUNT + 1];
    bool8 formFemale;
    bool8 promptHasForms;
    bool8 entryArrowsFade;
    bool8 entryArrows[DEX_ARROW_COUNT];
    u8 arrowSpriteIds[DEX_ARROW_COUNT];
    u8 cursorSpriteId;
    u8 hoverBarSpriteId;
    u8 scrollThumbSpriteIds[SCROLL_THUMB_SEGMENTS];
    u8 monSpriteId;
    u8 monShadowSpriteId;
    u8 typeIconSpriteIds[TYPE_ICON_COUNT];
    u8 typeIconCount;
    u8 formIconSpriteId;
    u8 formIcon;
    u16 monAnimTimer;
    u8 cursorAnimId;
    bool8 sortMenuOpen;
    u8 sortMenuRow;
    u8 scrollThumbAnimId;
    u32 cursorBobAnimId;
    u8 habitatFlags[MAPSEC_COUNT];
    u8 habitatTimes[MAPSEC_COUNT];
    u8 habitatView;
    u8 habitatReturnPage;
    struct HabitatMarker habitatMarkers[MAX_SPRITES];
    u8 habitatMarkerCount;
    u8 habitatStep;
    bool8 habitatGlowShown;
    u8 habitatGlowFrame;
    u8 habitatCursorX;
    u8 habitatCursorY;
    s8 habitatCursorDeltaX;
    s8 habitatCursorDeltaY;
    u8 habitatCursorMoveFrames;
    u8 habitatCursorSpriteId;
    bool8 habitatCursorShown;
    u8 habitatCursorBobTimer;
    u8 habitatCursorStepFrames;
    bool8 habitatCursorStepped;
    u8 hoverMapSec;
    u8 popupMapSec;
    bool8 popupStale;
    bool8 promptStale;
    u8 habitatMode;
    u8 popupAnimId;
    bool8 popupSlidePending;
    bool8 popupRight;
    bool8 popupShown;
};

static void SpriteCB_SlideCursorY(struct Sprite *);
static void SpriteCB_ScrollThumb(struct Sprite *);
static void SpriteCB_DexArrow(struct Sprite *);
static void SpriteCB_HabitatCursor(struct Sprite *);
static bool32 HabitatViewHasLocations(enum HabitatView view);
static void PrintPrompt(void);

static EWRAM_DATA struct SwShPokedex *sPokedex = NULL;
static EWRAM_DATA u16 sLastNatNum = 0;

static const u32 sSwShPokedex_Gfx[]                 = INCGFX_U32("graphics/pokedex/swsh/tiles.png", ".4bpp.smol");
static const u16 sSwShPokedex_Pal[]                 = INCGFX_U16("graphics/pokedex/swsh/tiles.png", ".gbapal");
static const u32 sSwShPokedex_BG3a_Tilemap[]        = INCGFX_U32("graphics/pokedex/swsh/bg3a.bin", ".smolTM");
static const u32 sSwShPokedex_BG3b_Tilemap[]        = INCGFX_U32("graphics/pokedex/swsh/bg3b.bin", ".smolTM");
static const u32 sSwShPokedex_BG2List_Tilemap[]     = INCGFX_U32("graphics/pokedex/swsh/bg2_list.bin", ".smolTM");
static const u32 sSwShPokedex_BG2Entry_Tilemap[]    = INCGFX_U32("graphics/pokedex/swsh/bg2_entry.bin", ".smolTM");
static const u8 sCaughtBallSwSh_Gfx[]                = INCGFX_U8("graphics/pokedex/swsh/caught_ball.png", ".4bpp");

static const u32 sHoverBar_Gfx[]                    = INCGFX_U32("graphics/pokedex/swsh/hover_bar.png", ".4bpp.smol");
static const u16 sHoverBar_Pal[]                    = INCGFX_U16("graphics/pokedex/swsh/hover_bar.png", ".gbapal");
static const u32 sArrows_Gfx[]                      = INCGFX_U32("graphics/pokedex/swsh/arrows.png", ".4bpp.smol");
static const u32 sFormIcons_Gfx[]                   = INCGFX_U32("graphics/pokedex/swsh/form_icons.png", ".4bpp.smol");
static const u32 sScrollThumb_Gfx[]                 = INCGFX_U32("graphics/pokedex/swsh/scroll_thumb.png", ".4bpp.smol");
static const u32 sHabitatUnknown_Gfx[]              = INCGFX_U32("graphics/pokedex/swsh/habitat_unknown.png", ".4bpp.smol");
static const u32 sHabitatMarker_Gfx[]               = INCGFX_U32("graphics/pokedex/swsh/habitat_marker.png", ".4bpp.smol");
static const u32 sHabitatCursor_Gfx[]               = INCGFX_U32("graphics/pokedex/swsh/habitat_cursor.png", ".4bpp.smol");
static const u32 sEncounterPopup_Gfx[]              = INCGFX_U32("graphics/pokedex/swsh/encounter_popup.png", ".4bpp.smol");
static const u8 sEncounterTypes_Gfx[]               = INCGFX_U8("graphics/pokedex/swsh/encounter_types.png", ".4bpp");
static const u8 sEncounterTimes_Gfx[]               = INCGFX_U8("graphics/pokedex/swsh/encounter_times.png", ".4bpp");
static const u32 sHabitatGlow_Gfx[]                 = INCGFX_U32("graphics/pokedex/area_glow.png", ".4bpp.smol");
static const u16 sHabitatGlow_Pal[]                 = INCGFX_U16("graphics/pokedex/area_glow.png", ".gbapal");
static const u32 sHabitatDot_Gfx[]                  = INCGFX_U32("graphics/pokedex/area_marker.png", ".4bpp.smol");
static const u16 sHabitatDot_Pal[]                  = INCGFX_U16("graphics/pokedex/area_marker.png", ".gbapal");

#include "data/pokedex_area_glow.h"

static const u8 sTextColors[][3] =
{
    // use BG pal 1
    [COLORID_LIST_SORT_TYPE]    = {0, 1, 2 },
    [COLORID_LIST_COUNT_NUM]    = {0, 1, 6 },
    [COLORID_LIST_REGION]       = {0, 5, 7 },
    [COLORID_LIST_UNSEEN]       = {0, 9, 4 },
    [COLORID_LIST_NORMAL]       = {0, 5, 4 },
    [COLORID_LIST_HOVER_INDEX]  = {0, 1, 10},
    [COLORID_LIST_HOVER_NAME]   = {0, 1, 2 },
    [COLORID_ENTRY_MAIN]        = {0, 5, 8 },
    [COLORID_ENTRY_LABEL]       = {0, 5, 3 },
    // use BG pal 0
    [COLORID_HABITAT_UNKNOWN]   = {0, 1, 4 },
    // use BG pal 2
    [COLORID_HABITAT_LOCATION]  = {0, 3, 1 },
};

struct SortRow
{
    u8 order;
    u8 flagId;
    const u8 *menuText;
    const u8 *label;
};

struct DexSortEntry
{
    u32 key;
    u16 natNum;
    u16 species;
};

enum
{
    SORT_ROW_NUMBER,
    SORT_ROW_NAME,
    SORT_ROW_WEIGHT,
    SORT_ROW_HEIGHT,
    SORT_ROW_COUNT,
};

#define SORT_MENU_ROW_BACK      SORT_ROW_COUNT
#define SORT_MENU_ROW_COUNT     (SORT_ROW_COUNT + 1)

static const struct SortRow sSortRows[SORT_ROW_COUNT] =
{
    [SORT_ROW_NUMBER] = {ORDER_NUMERICAL,    FLAG_GET_SEEN,   COMPOUND_STRING("By Number"), COMPOUND_STRING("By Number")},
    [SORT_ROW_NAME]   = {ORDER_ALPHABETICAL, FLAG_GET_SEEN,   COMPOUND_STRING("By Name"),   COMPOUND_STRING("A {RIGHT_ARROW} Z")},
    [SORT_ROW_WEIGHT] = {ORDER_HEAVIEST,     FLAG_GET_CAUGHT, COMPOUND_STRING("By Weight"), COMPOUND_STRING("Heaviest {RIGHT_ARROW} Lightest")},
    [SORT_ROW_HEIGHT] = {ORDER_TALLEST,      FLAG_GET_CAUGHT, COMPOUND_STRING("By Height"), COMPOUND_STRING("Tallest {RIGHT_ARROW} Shortest")},
};

static const u32 *const sBg2Tilemaps[] =
{
    [DEX_PAGE_LIST]     = sSwShPokedex_BG2List_Tilemap,
    [DEX_PAGE_ENTRY]    = sSwShPokedex_BG2Entry_Tilemap,
};

static const struct BgTemplate sBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = TEXT_CHAR_BASE,
        .mapBaseIndex = PROMPT_TILEMAP_BASE,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
    {
        .bg = 1,
        .charBaseIndex = TEXT_CHAR_BASE,
        .mapBaseIndex = PAGE_TEXT_TILEMAP_BASE,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0,
    },
    {
        .bg = 2,
        .charBaseIndex = GFX_CHAR_BASE,
        .mapBaseIndex = PAGE_GFX_TILEMAP_BASE,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0,
    },
    {
        .bg = 3,
        .charBaseIndex = GFX_CHAR_BASE,
        .mapBaseIndex = SLIDE_TILEMAP_BASE,
        .screenSize = 1,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0,
    },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_LIST] =
    {
        .bg = 1,
        .tilemapLeft = 13,
        .tilemapTop = 3,
        .width = WIN_LIST_WIDTH,
        .height = WIN_LIST_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_LIST_BASE_BLOCK,
    },
    [WIN_LIST_SORT_TYPE] =
    {
        .bg = 1,
        .tilemapLeft = 17,
        .tilemapTop = 0,
        .width = WIN_LIST_SORT_TYPE_WIDTH,
        .height = WIN_LIST_SORT_TYPE_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_LIST_SORT_TYPE_BASE_BLOCK,
    },
    [WIN_LIST_CAUGHT_SEEN_NUM] =
    {
        .bg = 1,
        .tilemapLeft = 7,
        .tilemapTop = 0,
        .width = WIN_LIST_CAUGHT_SEEN_NUM_WIDTH,
        .height = WIN_LIST_CAUGHT_SEEN_NUM_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_LIST_CAUGHT_SEEN_NUM_BASE_BLOCK,
    },
    [WIN_LIST_REGION] =
    {
        .bg = 1,
        .tilemapLeft = 1,
        .tilemapTop = 0,
        .width = WIN_LIST_REGION_WIDTH,
        .height = WIN_LIST_REGION_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_LIST_REGION_BASE_BLOCK,
    },
    [WIN_ENTRY_HEADER] =
    {
        .bg = 0,
        .tilemapLeft = 10,
        .tilemapTop = 0,
        .width = WIN_ENTRY_HEADER_WIDTH,
        .height = WIN_ENTRY_HEADER_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_ENTRY_HEADER_BASE_BLOCK,
    },
    [WIN_ENTRY_CATEGORY] =
    {
        .bg = 0,
        .tilemapLeft = 13,
        .tilemapTop = 3,
        .width = WIN_ENTRY_CATEGORY_WIDTH,
        .height = WIN_ENTRY_CATEGORY_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_ENTRY_CATEGORY_BASE_BLOCK,
    },
    [WIN_ENTRY_DESCRIPTION] =
    {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 9,
        .width = WIN_ENTRY_DESCRIPTION_WIDTH,
        .height = WIN_ENTRY_DESCRIPTION_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_ENTRY_DESCRIPTION_BASE_BLOCK,
    },
    [WIN_ENTRY_STATS] =
    {
        .bg = 1,
        .tilemapLeft = 12,
        .tilemapTop = 5,
        .width = WIN_ENTRY_STATS_WIDTH,
        .height = WIN_ENTRY_STATS_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_ENTRY_STATS_BASE_BLOCK,
    },
    [WIN_HABITAT_UNKNOWN] =
    {
        .bg = 1,
        .tilemapLeft = 9,
        .tilemapTop = 8,
        .width = WIN_HABITAT_UNKNOWN_WIDTH,
        .height = WIN_HABITAT_UNKNOWN_HEIGHT,
        .paletteNum = 0,
        .baseBlock = WIN_HABITAT_UNKNOWN_BASE_BLOCK,
    },
    [WIN_HABITAT_POPUP] =
    {
        .bg = 1,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = WIN_HABITAT_POPUP_WIDTH,
        .height = WIN_HABITAT_POPUP_HEIGHT,
        .paletteNum = HABITAT_POPUP_PAL_NUM,
        .baseBlock = WIN_HABITAT_POPUP_BASE_BLOCK,
    },
    [WIN_PROMPT] =
    {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 18,
        .width = WIN_PROMPT_WIDTH,
        .height = WIN_PROMPT_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_PROMPT_BASE_BLOCK,
    },
    [WIN_SORT_MENU] =
    {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 7,
        .width = WIN_SORT_MENU_WIDTH,
        .height = WIN_SORT_MENU_HEIGHT,
        .paletteNum = DEX_TEXT_PAL_NUM,
        .baseBlock = WIN_SORT_MENU_BASE_BLOCK,
    },
    DUMMY_WIN_TEMPLATE,
};

struct DexPageWindows
{
    u8 first;
    u8 end;
};

static const struct DexPageWindows sPageWindows[] =
{
    [DEX_PAGE_LIST]     = {WIN_LIST, WIN_ENTRY_HEADER},
    [DEX_PAGE_ENTRY]    = {WIN_ENTRY_HEADER, WIN_HABITAT_UNKNOWN},
    [DEX_PAGE_HABITAT]  = {WIN_HABITAT_UNKNOWN, WIN_PROMPT},
};

static const enum Species sSpeciesHiddenFromHabitat[] = { SPECIES_WYNAUT };

// unless listed here, any map sec drawn as an area on the region map is treated as a route
static const mapsec_u16_t sHabitatLandmarkOverrides[] =
{
    MAPSEC_SAFARI_ZONE,
};

static const mapsec_u16_t sMovingMapSections[] =
{
    MAPSEC_MARINE_CAVE,
    MAPSEC_UNDERWATER_MARINE_CAVE,
    MAPSEC_TERRA_CAVE,
};

static const u16 sFeebasData[][3] =
{
    {SPECIES_FEEBAS, MAP_GROUP(MAP_ROUTE119), MAP_NUM(MAP_ROUTE119)},
    {NUM_SPECIES}
};

static const mapsec_u16_t sLandmarkData[][2] =
{
    {MAPSEC_SKY_PILLAR,       FLAG_LANDMARK_SKY_PILLAR},
    {MAPSEC_SEAFLOOR_CAVERN,  FLAG_LANDMARK_SEAFLOOR_CAVERN},
    {MAPSEC_ALTERING_CAVE,    FLAG_LANDMARK_ALTERING_CAVE},
    {MAPSEC_MIRAGE_TOWER,     FLAG_LANDMARK_MIRAGE_TOWER},
    {MAPSEC_DESERT_UNDERPASS, FLAG_LANDMARK_DESERT_UNDERPASS},
    {MAPSEC_ARTISAN_CAVE,     FLAG_LANDMARK_ARTISAN_CAVE},
    {MAPSEC_NONE}
};

static const struct SpritePalette sSpritePalette_Dex =
{
    .data = sHoverBar_Pal,
    .tag = TAG_DEX_SPRITE_PAL,
};

static const struct OamData sOamData_Cursor =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = LIST_SPRITE_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_Cursor =
{
    .data = gCursorSwSh_Gfx,
    .size = (CURSOR_SIZE * CURSOR_SIZE) / 2,
    .tag = TAG_DEX_CURSOR
};

static const struct SpriteTemplate sSpriteTemplate_Cursor =
{
    .tileTag = TAG_DEX_CURSOR,
    .paletteTag = TAG_SWSH_UI_PAL,
    .oam = &sOamData_Cursor,
    .callback = SpriteCB_SlideCursorY,
};

static const struct OamData sOamData_HoverBar =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x16),
    .size = SPRITE_SIZE(32x16),
    .priority = LIST_SPRITE_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_HoverBar =
{
    .data = sHoverBar_Gfx,
    .size = (HOVER_BAR_PIECE_WIDTH * HOVER_BAR_PIECE_HEIGHT * HOVER_BAR_PIECES) / 2,
    .tag = TAG_DEX_HOVER_BAR
};

static const struct SpriteTemplate sSpriteTemplate_HoverBar =
{
    .tileTag = TAG_DEX_HOVER_BAR,
    .paletteTag = TAG_DEX_SPRITE_PAL,
    .oam = &sOamData_HoverBar,
};

static const struct Subsprite sSubsprites_HoverBar[] =
{
    { .x = HOVER_BAR_PIECE_X(0), .y = -HOVER_BAR_PIECE_HEIGHT / 2, .shape = SPRITE_SHAPE(32x16), .size = SPRITE_SIZE(32x16), .tileOffset = 0 * HOVER_BAR_PIECE_TILES, .priority = LIST_SPRITE_PRIORITY },
    { .x = HOVER_BAR_PIECE_X(1), .y = -HOVER_BAR_PIECE_HEIGHT / 2, .shape = SPRITE_SHAPE(32x16), .size = SPRITE_SIZE(32x16), .tileOffset = 1 * HOVER_BAR_PIECE_TILES, .priority = LIST_SPRITE_PRIORITY },
    { .x = HOVER_BAR_PIECE_X(2), .y = -HOVER_BAR_PIECE_HEIGHT / 2, .shape = SPRITE_SHAPE(32x16), .size = SPRITE_SIZE(32x16), .tileOffset = 2 * HOVER_BAR_PIECE_TILES, .priority = LIST_SPRITE_PRIORITY },
    { .x = HOVER_BAR_PIECE_X(3), .y = -HOVER_BAR_PIECE_HEIGHT / 2, .shape = SPRITE_SHAPE(32x16), .size = SPRITE_SIZE(32x16), .tileOffset = 3 * HOVER_BAR_PIECE_TILES, .priority = LIST_SPRITE_PRIORITY },
};

static const struct SubspriteTable sSubspriteTable_HoverBar[] =
{
    {
        .subspriteCount = ARRAY_COUNT(sSubsprites_HoverBar),
        .subsprites = sSubsprites_HoverBar
    }
};

static const struct OamData sOamData_ScrollThumb =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x32),
    .size = SPRITE_SIZE(8x32),
    .priority = LIST_SPRITE_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_ScrollThumb =
{
    .data = sScrollThumb_Gfx,
    .size = (SCROLL_THUMB_WIDTH * SCROLL_THUMB_HEIGHT) / 2,
    .tag = TAG_DEX_SCROLL_THUMB
};

static const struct SpriteTemplate sSpriteTemplate_ScrollThumb =
{
    .tileTag = TAG_DEX_SCROLL_THUMB,
    .paletteTag = TAG_DEX_SPRITE_PAL,
    .oam = &sOamData_ScrollThumb,
    .callback = SpriteCB_ScrollThumb,
};

static const struct OamData sOamData_TypeIcon =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_BLEND,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x16),
    .size = SPRITE_SIZE(32x16),
    .priority = TYPE_ICON_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_TypeIcons =
{
    .data = gMoveTypesSwSh_Gfx,
    .size = (NUMBER_OF_MON_TYPES + CONTEST_CATEGORIES_COUNT) * TYPE_ICON_TILES * TILE_SIZE_4BPP,
    .tag = TAG_DEX_TYPE_ICONS
};

static const struct SpriteTemplate sSpriteTemplate_TypeIcon =
{
    .tileTag = TAG_DEX_TYPE_ICONS,
    .paletteTag = TAG_NONE,
    .oam = &sOamData_TypeIcon,
    .callback = SpriteCallbackDummy,
};

static const struct OamData sOamData_Arrow =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .size = SPRITE_SIZE(8x8),
    .priority = ARROW_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_Arrows =
{
    .data = sArrows_Gfx,
    .size = ARROW_TILES * TILE_SIZE_4BPP,
    .tag = TAG_DEX_ARROWS
};

static const struct OamData sOamData_FormIcon =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_BLEND,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = FORM_ICON_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_FormIcons =
{
    .data = sFormIcons_Gfx,
    .size = DEX_FORM_ICON_COUNT * FORM_ICON_TILES * TILE_SIZE_4BPP,
    .tag = TAG_DEX_FORM_ICONS
};

static const struct SpriteTemplate sSpriteTemplate_FormIcon =
{
    .tileTag = TAG_DEX_FORM_ICONS,
    .paletteTag = TAG_DEX_SPRITE_PAL,
    .oam = &sOamData_FormIcon,
    .callback = SpriteCallbackDummy,
};

static const union AnimCmd sSpriteAnim_ArrowUp[] =
{
    ANIMCMD_FRAME(0, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_ArrowDown[] =
{
    ANIMCMD_FRAME(0, 0, FALSE, TRUE),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_ArrowLeft[] =
{
    ANIMCMD_FRAME(1, 0, FALSE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd sSpriteAnim_ArrowRight[] =
{
    ANIMCMD_FRAME(1, 0, TRUE, FALSE),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_Arrow[DEX_ARROW_COUNT] =
{
    [DEX_ARROW_UP] = sSpriteAnim_ArrowUp,
    [DEX_ARROW_DOWN] = sSpriteAnim_ArrowDown,
    [DEX_ARROW_LEFT] = sSpriteAnim_ArrowLeft,
    [DEX_ARROW_RIGHT] = sSpriteAnim_ArrowRight,
};

static const struct SpriteTemplate sSpriteTemplate_Arrow =
{
    .tileTag = TAG_DEX_ARROWS,
    .paletteTag = TAG_DEX_SPRITE_PAL,
    .oam = &sOamData_Arrow,
    .anims = sSpriteAnimTable_Arrow,
    .callback = SpriteCB_DexArrow,
};

static const struct
{
    u8 x;
    u8 y;
    s8 dirX;
    s8 dirY;
} sArrowInfo[DEX_ARROW_COUNT] =
{
    [DEX_ARROW_UP]    = {102, 4,   0, -1},
    [DEX_ARROW_DOWN]  = {102, 24,  0,  1},
    [DEX_ARROW_LEFT]  = {78,  14, -1,  0},
    [DEX_ARROW_RIGHT] = {234, 14,  1,  0},
};

static const struct OamData sOamData_HabitatMarker =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = HABITAT_MARKER_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_HabitatMarker =
{
    .data = sHabitatMarker_Gfx,
    .size = (HABITAT_MARKER_SIZE * HABITAT_MARKER_SIZE) / 2,
    .tag = TAG_DEX_HABITAT_MARKER
};

static const struct SpriteTemplate sSpriteTemplate_HabitatMarker =
{
    .tileTag = TAG_DEX_HABITAT_MARKER,
    .paletteTag = TAG_DEX_SPRITE_PAL,
    .oam = &sOamData_HabitatMarker,
    .callback = SpriteCallbackDummy,
};

static const struct OamData sOamData_HabitatDot =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_BLEND,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = HABITAT_MARKER_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_HabitatDot =
{
    .data = sHabitatDot_Gfx,
    .size = (HABITAT_MARKER_SIZE * HABITAT_MARKER_SIZE) / 2,
    .tag = TAG_DEX_HABITAT_DOT
};

static const struct SpritePalette sSpritePalette_HabitatDot =
{
    .data = sHabitatDot_Pal,
    .tag = TAG_DEX_HABITAT_DOT,
};

static const struct SpriteTemplate sSpriteTemplate_HabitatDot =
{
    .tileTag = TAG_DEX_HABITAT_DOT,
    .paletteTag = TAG_DEX_HABITAT_DOT,
    .oam = &sOamData_HabitatDot,
    .callback = SpriteCallbackDummy,
};

static const struct OamData sOamData_HabitatCursor =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = HABITAT_CURSOR_PRIORITY,
};

static const struct CompressedSpriteSheet sSpriteSheet_HabitatCursor =
{
    .data = sHabitatCursor_Gfx,
    .size = (HABITAT_CURSOR_SIZE * HABITAT_CURSOR_SIZE) / 2,
    .tag = TAG_DEX_HABITAT_CURSOR
};

static const struct SpriteTemplate sSpriteTemplate_HabitatCursor =
{
    .tileTag = TAG_DEX_HABITAT_CURSOR,
    .paletteTag = TAG_DEX_SPRITE_PAL,
    .oam = &sOamData_HabitatCursor,
    .callback = SpriteCB_HabitatCursor,
};

static void VBlankCB_SwShPokedex(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_SwShPokedex(void)
{
    RunTasks();
    DoScheduledBgTilemapCopiesToVram();
    AdvanceComfyAnimations();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void BlitCaughtBall(u32 windowId, enum DexBall ball, u32 x, u32 y)
{
    BlitBitmapToWindow(windowId, sCaughtBallSwSh_Gfx + ball * BALL_TILE_COUNT * TILE_SIZE_4BPP, x, y, BALL_WIDTH, BALL_HEIGHT);
}

static void PrintDexText(u32 windowId, u32 fontId, u32 x, u32 y, enum DexTextColor color, const u8 *str)
{
    AddTextPrinterParameterized3(windowId, fontId, x, y, sTextColors[color], TEXT_SKIP_DRAW, str);
}

static void PrintCount(u32 windowId, u32 x, u32 count)
{
    ConvertIntToDecimalStringN(gStringVar1, count, STR_CONV_MODE_LEFT_ALIGN, DEX_COUNT_DIGITS);
    PrintDexText(windowId, FONT_NARROW, x + GetStringCenterAlignXOffset(FONT_NARROW, gStringVar1, COUNT_NUM_SPAN),
                 LIST_TOP_BAR_TEXT_Y, COLORID_LIST_COUNT_NUM, gStringVar1);
}

static u32 GetActiveSortRow(void)
{
    for (u32 row = 0; row < SORT_ROW_COUNT; row++)
    {
        if (sSortRows[row].order == gSaveBlock2Ptr->pokedex.order)
        {
            return row;
        }
    }
    return SORT_ROW_NUMBER;
}

static s32 GetNameSortKey(u32 c)
{
    if (c == EOS)
    {
        return -1;
    }
    if (c >= CHAR_0 && c <= CHAR_9)
    {
        return c - CHAR_0 + CHAR_A;
    }
    if (c >= CHAR_A)
    {
        return c + CHAR_9 - CHAR_0 + 1;
    }
    return c;
}

static s32 CompareSpeciesNames(const u8 *a, const u8 *b)
{
    while (*a == *b && *a != EOS)
    {
        a++;
        b++;
    }
    return GetNameSortKey(*a) - GetNameSortKey(*b);
}

static u32 GetSortKey(u32 row, enum Species species)
{
    switch (row)
    {
    case SORT_ROW_WEIGHT:
        return ~GetSpeciesWeight(species);
    case SORT_ROW_HEIGHT:
        return ~GetSpeciesHeight(species);
    }

    const u8 *name = GetSpeciesName(species);
    u32 key = 0;

    for (u32 i = 0; i < sizeof(key); i++)
    {
        key = (key << 8) | (GetNameSortKey(*name) + 1);
        if (*name != EOS)
        {
            name++;
        }
    }

    return key;
}

static bool32 IsSortedAfter(u32 row, const struct DexSortEntry *a, const struct DexSortEntry *b)
{
    if (a->key != b->key)
        return a->key > b->key;

    if (row == SORT_ROW_NAME)
        return CompareSpeciesNames(GetSpeciesName(a->species), GetSpeciesName(b->species)) > 0;

    return FALSE;
}

static void MergeSortedRuns(u32 row, const struct DexSortEntry *src, struct DexSortEntry *dst, u32 left, u32 mid, u32 end)
{
    u32 l = left;
    u32 r = mid;

    for (u32 i = left; i < end; i++)
    {
        if (l == mid || (r < end && IsSortedAfter(row, &src[l], &src[r])))
        {
            dst[i] = src[r++];
        }
        else
        {
            dst[i] = src[l++];
        }
    }
}

static void BuildSortedDexList(u32 row)
{
    u16 *speciesMap = AllocZeroed((NATIONAL_DEX_COUNT + 1) * sizeof(u16));
    struct DexSortEntry *entries = Alloc(NATIONAL_DEX_COUNT * sizeof(*entries));

    for (u32 species = 1; species < NUM_SPECIES; species++)
    {
        if (!IsSpeciesEnabled(species))
        {
            continue;
        }

        u32 natNum = SpeciesToNationalPokedexNum(species);

        if (speciesMap[natNum] == SPECIES_NONE)
        {
            speciesMap[natNum] = species;
        }
    }

    sPokedex->listCount = 0;
    for (u32 natNum = 1; natNum <= NATIONAL_DEX_COUNT; natNum++)
    {
        if (GetSetPokedexFlag(natNum, sSortRows[row].flagId))
        {
            struct DexSortEntry *entry = &entries[sPokedex->listCount++];

            entry->natNum = natNum;
            entry->species = speciesMap[natNum];
            entry->key = GetSortKey(row, entry->species);
        }
    }

    Free(speciesMap);

    struct DexSortEntry *scratch = Alloc(NATIONAL_DEX_COUNT * sizeof(*scratch));

    for (u32 width = 1; width < sPokedex->listCount; width *= 2)
    {
        for (u32 left = 0; left < sPokedex->listCount; left += 2 * width)
        {
            u32 mid = min(left + width, sPokedex->listCount);
            u32 end = min(left + 2 * width, sPokedex->listCount);

            MergeSortedRuns(row, entries, scratch, left, mid, end);
        }

        struct DexSortEntry *swap = entries;

        entries = scratch;
        scratch = swap;
    }

    for (u32 i = 0; i < sPokedex->listCount; i++)
    {
        sPokedex->listNatNum[i] = entries[i].natNum;
    }

    Free(entries);
    Free(scratch);
}

static void BuildDexList(void)
{
    u32 row = GetActiveSortRow();
    u32 first = 0;
    u32 last = 0;

    if (row != SORT_ROW_NUMBER)
    {
        BuildSortedDexList(row);
        return;
    }

    for (u32 natNum = 1; natNum <= NATIONAL_DEX_COUNT; natNum++)
    {
        if (GetSetPokedexFlag(natNum, FLAG_GET_SEEN))
        {
            if (first == 0)
            {
                first = natNum;
            }
            last = natNum;
        }
    }

    sPokedex->listCount = 0;
    for (u32 natNum = first; natNum <= last; natNum++)
    {
        sPokedex->listNatNum[sPokedex->listCount++] = natNum;
    }
}

static bool32 IsListIndexSeen(u32 index)
{
    return GetSetPokedexFlag(sPokedex->listNatNum[index], FLAG_GET_SEEN);
}

static void PrintDexNumber(u32 windowId, u32 x, u32 y, enum DexTextColor color, u32 natNum)
{
    const u8 *prefix = COMPOUND_STRING("{NO}.{CLEAR 2}");

    PrintDexText(windowId, FONT_NARROW, x, y, color, prefix);
    ConvertIntToDecimalStringN(gStringVar1, natNum, STR_CONV_MODE_LEADING_ZEROS, DEX_NUM_DIGITS);
    PrintDexText(windowId, FONT_SMALL, x + GetStringWidth(FONT_NARROW, prefix, 0), y + DEX_SMALL_FONT_Y, color, gStringVar1);
}

static void FormatHeight(u8 *dst, enum Species species)
{
    u32 inches = GetSpeciesHeight(species) * 10000 / CM_PER_INCH_FACTOR;

    if (inches % 10 >= 5)
    {
        inches += 10;
    }
    u32 feet = inches / INCHES_IN_FOOT_FACTOR;
    inches = (inches - feet * INCHES_IN_FOOT_FACTOR) / 10;
    dst = ConvertIntToDecimalStringN(dst, feet, STR_CONV_MODE_LEFT_ALIGN, ENTRY_FEET_DIGITS);
    *dst++ = CHAR_SGL_QUOTE_RIGHT;
    dst = ConvertIntToDecimalStringN(dst, inches, STR_CONV_MODE_LEFT_ALIGN, ENTRY_INCHES_DIGITS);
    *dst++ = CHAR_DBL_QUOTE_RIGHT;
    *dst = EOS;
}

static void FormatWeight(u8 *dst, enum Species species)
{
    u32 lbs = (u32)((u64)GetSpeciesWeight(species) * 10000000 / DECAGRAMS_IN_POUND);

    if (lbs % 10 >= 5)
    {
        lbs += 10;
    }
    dst = ConvertIntToDecimalStringN(dst, lbs / 100, STR_CONV_MODE_LEFT_ALIGN, ENTRY_POUNDS_DIGITS);
    *dst++ = CHAR_DEC_SEPARATOR;
    dst = ConvertIntToDecimalStringN(dst, lbs / 10 % 10, STR_CONV_MODE_LEFT_ALIGN, 1);
    StringCopy(dst, COMPOUND_STRING("{CLEAR 2}lb"));
}

static void ClearRow(u32 row)
{
    u32 rowSize = WIN_LIST_WIDTH * (LIST_ROW_HEIGHT / TILE_HEIGHT) * TILE_SIZE_4BPP;

    CpuFastFill8(PIXEL_FILL(0), gWindows[WIN_LIST].tileData + row * rowSize, rowSize);
}

static void PrintRow(u32 row)
{
    u32 index = sPokedex->listScroll + row;
    u32 y = row * LIST_ROW_HEIGHT;

    ClearRow(row);
    if (index >= sPokedex->listCount)
    {
        return;
    }

    u32 natNum = sPokedex->listNatNum[index];
    enum Species species = NationalPokedexNumToSpecies(natNum);
    bool32 hover = (index == sPokedex->listCursor);
    bool32 seen = IsListIndexSeen(index);
    enum DexTextColor indexColor = COLORID_LIST_UNSEEN;
    enum DexTextColor nameColor = COLORID_LIST_UNSEEN;

    if (seen)
    {
        indexColor = hover ? COLORID_LIST_HOVER_INDEX : COLORID_LIST_NORMAL;
        nameColor = hover ? COLORID_LIST_HOVER_NAME : COLORID_LIST_NORMAL;
    }

    switch (GetActiveSortRow())
    {
    case SORT_ROW_WEIGHT:
        FormatWeight(gStringVar1, species);
        PrintDexText(WIN_LIST, FONT_SMALL, LIST_INDEX_X, y + DEX_SMALL_FONT_Y, indexColor, gStringVar1);
        break;
    case SORT_ROW_HEIGHT:
        FormatHeight(gStringVar1, species);
        PrintDexText(WIN_LIST, FONT_SMALL, LIST_INDEX_X, y + DEX_SMALL_FONT_Y, indexColor, gStringVar1);
        break;
    default:
        PrintDexNumber(WIN_LIST, LIST_INDEX_X, y, indexColor, natNum);
        break;
    }

    if (!seen)
    {
        PrintDexText(WIN_LIST, FONT_SMALL, LIST_NAME_X, y + DEX_SMALL_FONT_Y, nameColor, COMPOUND_STRING("?????"));
        return;
    }

    const u8 *name = GetSpeciesName(species);

    PrintDexText(WIN_LIST, GetFontIdToFit(name, FONT_NARROW, 0, LIST_NAME_FIT_WIDTH), LIST_NAME_X, y, nameColor, name);
    if (GetSetPokedexFlag(natNum, FLAG_GET_CAUGHT))
    {
        BlitCaughtBall(WIN_LIST, hover ? BALL_CAUGHT_HOVER : BALL_CAUGHT_NORMAL, LIST_BALL_X, y);
    }
    else
    {
        BlitCaughtBall(WIN_LIST, hover ? BALL_SEEN_HOVER : BALL_SEEN_NORMAL, LIST_BALL_X, y);
    }
}

static void PrintAll(void)
{
    FillWindowPixelBuffer(WIN_LIST, PIXEL_FILL(0));
    for (u32 row = 0; row < LIST_ROWS_SHOWN; row++)
    {
        PrintRow(row);
    }
}

static u32 ScrollThumb_Length(u32 total)
{
    if (total <= LIST_ROWS_SHOWN)
    {
        return 0;
    }
    return max(SCROLL_TRACK_LEN * LIST_ROWS_SHOWN / total, SCROLL_THUMB_MIN_LEN);
}

static u32 ScrollThumb_Offset(u32 total, u32 index)
{
    u32 len = ScrollThumb_Length(total);

    if (len == 0)
    {
        return 0;
    }
    return index * (SCROLL_TRACK_LEN - len) / (total - 1);
}

static u32 ScrollThumb_SegmentSize(u32 len)
{
    if (len >= SCROLL_THUMB_HEIGHT)
    {
        return SCROLL_THUMB_HEIGHT;
    }
    if (len >= SCROLL_THUMB_HEIGHT / 2)
    {
        return SCROLL_THUMB_HEIGHT / 2;
    }
    return SCROLL_THUMB_MIN_LEN;
}

static u32 ScrollThumb_SegmentCount(u32 len)
{
    u32 size = ScrollThumb_SegmentSize(len);

    return (len + size - 1) / size;
}

static u32 ScrollThumb_SegmentOffset(u32 len, u32 index)
{
    u32 size = ScrollThumb_SegmentSize(len);

    return (index == ScrollThumb_SegmentCount(len) - 1) ? len - size : index * size;
}

static void ScrollThumb_SetSegmentOam(struct Sprite *sprite, u32 size)
{
    switch (size)
    {
    case SCROLL_THUMB_HEIGHT:
        sprite->oam.shape = SPRITE_SHAPE(8x32);
        sprite->oam.size = SPRITE_SIZE(8x32);
        break;
    case SCROLL_THUMB_HEIGHT / 2:
        sprite->oam.shape = SPRITE_SHAPE(8x16);
        sprite->oam.size = SPRITE_SIZE(8x16);
        break;
    default:
        sprite->oam.shape = SPRITE_SHAPE(8x8);
        sprite->oam.size = SPRITE_SIZE(8x8);
        break;
    }
    CalcCenterToCornerVec(sprite, sprite->oam.shape, sprite->oam.size, sprite->oam.affineMode);
}

static void SpriteCB_SlideCursorY(struct Sprite *sprite)
{
    UpdateCursorBob(sprite, sPokedex->cursorBobAnimId);

    sprite->y = ReadComfyAnimValueSmooth(&gComfyAnims[sPokedex->cursorAnimId]);
    if (sPokedex->sortMenuOpen)
    {
        sprite->x = SORT_MENU_CURSOR_X;
        sprite->oam.priority = SORT_MENU_SPRITE_PRIORITY;
        gSprites[sPokedex->hoverBarSpriteId].y = LIST_ROW_CENTER_Y(sPokedex->listCursor - sPokedex->listScroll);
    }
    else
    {
        sprite->x = CURSOR_X;
        sprite->oam.priority = LIST_SPRITE_PRIORITY;
        gSprites[sPokedex->hoverBarSpriteId].y = sprite->y;
    }
    gSprites[sPokedex->hoverBarSpriteId].invisible = !(sPokedex->spriteAlpha > 0 && IsListIndexSeen(sPokedex->listCursor));
}

static void SpriteCB_ScrollThumb(struct Sprite *sprite)
{
    u32 len = ScrollThumb_Length(sPokedex->listCount);
    u32 index = sprite->data[0];

    if (sPokedex->spriteAlpha == 0 || len == 0 || index >= ScrollThumb_SegmentCount(len))
    {
        sprite->invisible = TRUE;
        return;
    }

    u32 size = ScrollThumb_SegmentSize(len);
    ScrollThumb_SetSegmentOam(sprite, size);
    sprite->y = LIST_TOP_Y + size / 2 + ScrollThumb_SegmentOffset(len, index);
    sprite->y2 = ReadComfyAnimValueSmooth(&gComfyAnims[sPokedex->scrollThumbAnimId]);
    sprite->invisible = FALSE;
}

static void LoadListSpriteGfx(void)
{
    LoadSpritePalette(&gSpritePalette_SwShUI);
    LoadSpritePalette(&sSpritePalette_Dex);
    LoadCompressedSpriteSheet(&sSpriteSheet_Cursor);
    LoadCompressedSpriteSheet(&sSpriteSheet_HoverBar);
    LoadCompressedSpriteSheet(&sSpriteSheet_ScrollThumb);
    LoadCompressedSpriteSheet(&sSpriteSheet_TypeIcons);
    LoadCompressedSpriteSheet(&sSpriteSheet_Arrows);
    LoadCompressedSpriteSheet(&sSpriteSheet_FormIcons);
    if (SWSH_DEX_HABITAT_GLOWS)
    {
        LoadSpritePalette(&sSpritePalette_HabitatDot);
        LoadCompressedSpriteSheet(&sSpriteSheet_HabitatDot);
    }
    else
    {
        LoadCompressedSpriteSheet(&sSpriteSheet_HabitatMarker);
    }
    LoadCompressedSpriteSheet(&sSpriteSheet_HabitatCursor);
    LoadPalette(gMoveTypesSwSh_Pal, OBJ_PLTT_ID(TYPE_ICON_PAL_SLOT), TYPE_ICON_PAL_COUNT * PLTT_SIZE_4BPP);
}

static void CreateListSprites(void)
{
    u32 cursorY = LIST_ROW_CENTER_Y(sPokedex->listCursor - sPokedex->listScroll);
    u32 thumbOffset = ScrollThumb_Offset(sPokedex->listCount, sPokedex->listCursor);

    sPokedex->cursorAnimId = CreateComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = Q_24_8(cursorY),
        .to = Q_24_8(cursorY),
        .durationFrames = 1,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    });
    sPokedex->scrollThumbAnimId = CreateComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = Q_24_8(thumbOffset),
        .to = Q_24_8(thumbOffset),
        .durationFrames = 1,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    });
    sPokedex->popupAnimId = CreateComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = Q_24_8(HABITAT_POPUP_HIDDEN_Y),
        .to = Q_24_8(HABITAT_POPUP_HIDDEN_Y),
        .durationFrames = 1,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    });

    sPokedex->hoverBarSpriteId = CreateSprite(&sSpriteTemplate_HoverBar, HOVER_BAR_X, cursorY, SUBPRIORITY_HOVER_BAR);
    SetSubspriteTables(&gSprites[sPokedex->hoverBarSpriteId], sSubspriteTable_HoverBar);

    sPokedex->cursorSpriteId = CreateSprite(&sSpriteTemplate_Cursor, CURSOR_X, cursorY, SUBPRIORITY_CURSOR);
    StartCursorBob(sPokedex->cursorSpriteId, &sPokedex->cursorBobAnimId);

    for (u32 i = 0; i < SCROLL_THUMB_SEGMENTS; i++)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_ScrollThumb, SCROLL_THUMB_X, 0, SUBPRIORITY_THUMB);

        sPokedex->scrollThumbSpriteIds[i] = spriteId;
        gSprites[spriteId].data[0] = i;
        gSprites[spriteId].invisible = TRUE;
    }
}

static void CreateTypeIconSprites(void)
{
    for (u32 i = 0; i < TYPE_ICON_COUNT; i++)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_TypeIcon, TYPE_ICON_X + i * TYPE_ICON_X_STEP, TYPE_ICON_Y, SUBPRIORITY_TYPE_ICON);

        sPokedex->typeIconSpriteIds[i] = spriteId;
        gSprites[spriteId].invisible = TRUE;
    }

    sPokedex->formIconSpriteId = CreateSprite(&sSpriteTemplate_FormIcon, FORM_ICON_X, FORM_ICON_Y, SUBPRIORITY_FORM_ICON);
    gSprites[sPokedex->formIconSpriteId].invisible = TRUE;
}

static void UpdateTypeIconVisibility(void)
{
    for (u32 i = 0; i < TYPE_ICON_COUNT; i++)
    {
        bool32 shown = (sPokedex->bg1Alpha > 0 || (sPokedex->entryPersistMask & (1 << i)));

        gSprites[sPokedex->typeIconSpriteIds[i]].invisible = !(sPokedex->bg1Page == DEX_PAGE_ENTRY && shown && i < sPokedex->typeIconCount);
    }
    gSprites[sPokedex->formIconSpriteId].invisible = !(sPokedex->bg1Page == DEX_PAGE_ENTRY && (sPokedex->bg1Alpha > 0 || (sPokedex->entryPersistMask & ENTRY_PERSIST_FORM_ICON))
                                                       && sPokedex->formIcon != DEX_FORM_ICON_NONE);
}

static void SetEntryPersistMask(u32 mask)
{
    sPokedex->entryPersistMask = mask;
    for (u32 i = 0; i < TYPE_ICON_COUNT; i++)
    {
        gSprites[sPokedex->typeIconSpriteIds[i]].oam.objMode = (mask & (1 << i)) ? ST_OAM_OBJ_NORMAL : ST_OAM_OBJ_BLEND;
    }
    gSprites[sPokedex->formIconSpriteId].oam.objMode = (mask & ENTRY_PERSIST_FORM_ICON) ? ST_OAM_OBJ_NORMAL : ST_OAM_OBJ_BLEND;
    UpdateTypeIconVisibility();
}

static void SetBg0PageWindows(bool32 show)
{
    bool32 changed = FALSE;

    for (u32 i = sPageWindows[sPokedex->bg1Page].first; i < sPageWindows[sPokedex->bg1Page].end; i++)
    {
        if (sWindowTemplates[i].bg == 0)
        {
            if (show)
            {
                PutWindowTilemap(i);
            }
            else
            {
                ClearWindowTilemap(i);
            }
            changed = TRUE;
        }
    }

    if (changed)
    {
        CopyBgTilemapBufferToVram(0);
    }
}

static void ClearEntryKeepStatic(void)
{
    if (sPokedex->entryKeepStatic && sPokedex->bg1Alpha == 0)
    {
        SetBg0PageWindows(FALSE);
    }
    sPokedex->entryKeepStatic = FALSE;
    SetEntryPersistMask(0);
}

#define sArrow      data[0]
#define sNudging    data[1]
#define sTimer      data[2]
#define sStep       data[3]
#define sShown      data[4]

static void CreateArrowSprites(void)
{
    for (u32 i = 0; i < DEX_ARROW_COUNT; i++)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_Arrow, sArrowInfo[i].x, sArrowInfo[i].y, SUBPRIORITY_ARROW);

        StartSpriteAnim(&gSprites[spriteId], i);
        gSprites[spriteId].sArrow = i;
        gSprites[spriteId].invisible = TRUE;
        sPokedex->arrowSpriteIds[i] = spriteId;
    }
}

static void NudgeArrow(enum DexArrow arrow)
{
    struct Sprite *sprite = &gSprites[sPokedex->arrowSpriteIds[arrow]];

    sprite->x2 = 0;
    sprite->y2 = 0;
    sprite->sTimer = 0;
    sprite->sStep = 0;
    sprite->sNudging = TRUE;
}

static void SpriteCB_DexArrow(struct Sprite *sprite)
{
    bool32 onEntry = (sPokedex->bg1Page == DEX_PAGE_ENTRY);

    if (sprite->sNudging && ++sprite->sTimer >= ARROW_NUDGE_FRAMES)
    {
        sprite->sTimer = 0;
        if (sprite->sStep < ARROW_NUDGE_STEPS)
        {
            sprite->sStep++;
            sprite->x2 += sArrowInfo[sprite->sArrow].dirX;
            sprite->y2 += sArrowInfo[sprite->sArrow].dirY;
        }
        else
        {
            sprite->x2 = 0;
            sprite->y2 = 0;
            sprite->sNudging = FALSE;
        }
    }

    if (sPokedex->entryArrows[sprite->sArrow])
    {
        sprite->sShown = TRUE;
    }
    else if (!sprite->sNudging)
    {
        sprite->sShown = FALSE;
    }

    if (sPokedex->entryArrowsFade)
    {
        sprite->oam.objMode = ST_OAM_OBJ_BLEND;
        sprite->invisible = !(sprite->sShown && onEntry && sPokedex->bg1Alpha > 0);
    }
    else
    {
        sprite->oam.objMode = ST_OAM_OBJ_NORMAL;
        sprite->invisible = !(sprite->sShown && onEntry);
    }
}

#undef sArrow
#undef sNudging
#undef sTimer
#undef sStep
#undef sShown

static void SetTypeIcons(enum Species species)
{
    enum Type types[TYPE_ICON_COUNT] = {GetSpeciesType(species, 0), GetSpeciesType(species, 1)};

    sPokedex->typeIconCount = (types[1] == types[0]) ? 1 : TYPE_ICON_COUNT;
    for (u32 i = 0; i < sPokedex->typeIconCount; i++)
    {
        struct Sprite *sprite = &gSprites[sPokedex->typeIconSpriteIds[i]];

        sprite->oam.tileNum = GetSpriteTileStartByTag(TAG_DEX_TYPE_ICONS) + types[i] * TYPE_ICON_TILES;
        sprite->oam.paletteNum = gTypesInfo[types[i]].palette;
    }
}

static void DestroyListSprites(void)
{
    DestroySprite(&gSprites[sPokedex->cursorSpriteId]);
    DestroySprite(&gSprites[sPokedex->hoverBarSpriteId]);
    for (u32 i = 0; i < SCROLL_THUMB_SEGMENTS; i++)
    {
        DestroySprite(&gSprites[sPokedex->scrollThumbSpriteIds[i]]);
    }
    for (u32 i = 0; i < TYPE_ICON_COUNT; i++)
    {
        DestroySprite(&gSprites[sPokedex->typeIconSpriteIds[i]]);
    }
    DestroySprite(&gSprites[sPokedex->formIconSpriteId]);
    for (u32 i = 0; i < DEX_ARROW_COUNT; i++)
    {
        DestroySprite(&gSprites[sPokedex->arrowSpriteIds[i]]);
    }
    FreeSpriteTilesByTag(TAG_DEX_CURSOR);
    FreeSpriteTilesByTag(TAG_DEX_HOVER_BAR);
    FreeSpriteTilesByTag(TAG_DEX_SCROLL_THUMB);
    FreeSpriteTilesByTag(TAG_DEX_TYPE_ICONS);
    FreeSpriteTilesByTag(TAG_DEX_ARROWS);
    FreeSpriteTilesByTag(TAG_DEX_FORM_ICONS);
    FreeSpriteTilesByTag(TAG_DEX_HABITAT_MARKER);
    FreeSpriteTilesByTag(TAG_DEX_HABITAT_CURSOR);
    FreeSpriteTilesByTag(TAG_DEX_HABITAT_DOT);
    FreeSpritePaletteByTag(TAG_SWSH_UI_PAL);
    FreeSpritePaletteByTag(TAG_DEX_SPRITE_PAL);
    FreeSpritePaletteByTag(TAG_DEX_HABITAT_DOT);
    ReleaseComfyAnim(sPokedex->cursorAnimId);
    ReleaseComfyAnim(sPokedex->cursorBobAnimId);
    ReleaseComfyAnim(sPokedex->scrollThumbAnimId);
    ReleaseComfyAnim(sPokedex->popupAnimId);
}

struct DexForm
{
    enum Species species;
    bool32 female;
};

static const u16 sBaseOnlyDexSpecies[] = {
    SPECIES_UNOWN,
    SPECIES_ARCEUS,
    SPECIES_VIVILLON,
    SPECIES_FURFROU,
    SPECIES_SILVALLY,
    SPECIES_ALCREMIE
};

static bool32 IsBaseOnlyDexSpecies(enum Species species)
{
    for (u32 i = 0; i < ARRAY_COUNT(sBaseOnlyDexSpecies); i++)
    {
        if (sBaseOnlyDexSpecies[i] == species)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static bool32 DoSpeciesLookSameInDex(enum Species a, enum Species b)
{
    return gSpeciesInfo[a].frontPic == gSpeciesInfo[b].frontPic
        && gSpeciesInfo[a].palette == gSpeciesInfo[b].palette
        && gSpeciesInfo[a].description == gSpeciesInfo[b].description;
}

static bool32 IsDexDynamaxForm(enum Species species)
{
    return gSpeciesInfo[species].isGigantamax || species == SPECIES_ETERNATUS_ETERNAMAX;
}

static bool32 IsDexGenderSplitForm(enum Species base, enum Species species)
{
    return gSpeciesInfo[base].genderRatio == MON_MALE && gSpeciesInfo[species].genderRatio == MON_FEMALE;
}

static bool32 IsDexFormGroupShown(enum Species base, enum Species species)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[species];

    if (info->isMegaEvolution || info->isPrimalReversion)
    {
        return SWSH_DEX_FORMS_MEGA;
    }
    if (IsDexDynamaxForm(species))
    {
        return SWSH_DEX_FORMS_GMAX;
    }
    if (info->isTeraForm)
    {
        return SWSH_DEX_FORMS_TERA;
    }
    if (info->isAlolanForm || info->isGalarianForm || info->isHisuianForm || info->isPaldeanForm)
    {
        return SWSH_DEX_FORMS_REGIONAL;
    }
    if (gFusionTablePointers[species] != NULL || info->isUltraBurst)
    {
        return SWSH_DEX_FORMS_FUSION;
    }
    if (base == SPECIES_PIKACHU)
    {
        return SWSH_DEX_FORMS_PIKACHU;
    }
    if (IsDexGenderSplitForm(base, species))
    {
        return SWSH_DEX_FORMS_GENDER;
    }
    return SWSH_DEX_FORMS_OTHER;
}

static bool32 IsDexFormShown(const u16 *formTable, u32 formId)
{
    enum Species species = formTable[formId];

    if (!IsSpeciesEnabled(species) || species == SPECIES_PICHU_SPIKY_EARED)
    {
        return FALSE;
    }
    if (species == SPECIES_GRENINJA_ASH && GetConfig(B_BATTLE_BOND) >= GEN_9)
    {
        return FALSE;
    }
    if (IsBaseOnlyDexSpecies(formTable[0]) && !gSpeciesInfo[species].isGigantamax)
    {
        return FALSE;
    }
    if (!IsDexFormGroupShown(formTable[0], species))
    {
        return FALSE;
    }
    for (u32 i = 0; i < formId; i++)
    {
        if (DoSpeciesLookSameInDex(species, formTable[i]))
        {
            return FALSE;
        }
    }
    return TRUE;
}

static bool32 HasFemaleDexGfx(enum Species species)
{
#if P_GENDER_DIFFERENCES
    if (!SWSH_DEX_FORMS_GENDER)
    {
        return FALSE;
    }
    return gSpeciesInfo[species].frontPicFemale != NULL || gSpeciesInfo[species].paletteFemale != NULL;
#else
    return FALSE;
#endif
}

static bool32 IsMegaOrGigantamax(enum Species species)
{
    return gSpeciesInfo[species].isMegaEvolution || gSpeciesInfo[species].isGigantamax;
}

static enum DexFormIcon GetDexFormIcon(void)
{
    enum Species species = sPokedex->formSpecies;
    u32 natNum = sPokedex->listNatNum[sPokedex->listCursor];

    if (gSpeciesInfo[species].isPrimalReversion)
    {
        return GET_BASE_SPECIES_ID(species) == SPECIES_KYOGRE ? DEX_FORM_ICON_ALPHA : DEX_FORM_ICON_OMEGA;
    }
    if (gSpeciesInfo[species].isMegaEvolution)
    {
        return DEX_FORM_ICON_MEGA;
    }
    if (IsDexDynamaxForm(species))
    {
        return DEX_FORM_ICON_DYNAMAX;
    }
    if (gSpeciesInfo[species].isTeraForm)
    {
        return DEX_FORM_ICON_TERA;
    }
    if (!GetSetPokedexFlag(natNum, FLAG_GET_CAUGHT))
    {
        return DEX_FORM_ICON_NONE;
    }
    if (HasFemaleDexGfx(species))
    {
        return sPokedex->formFemale ? DEX_FORM_ICON_FEMALE : DEX_FORM_ICON_MALE;
    }

    enum Species base = NationalPokedexNumToSpecies(natNum);
    const u16 *formTable = GetSpeciesFormTable(base);

    if (IsDexGenderSplitForm(base, species))
    {
        return DEX_FORM_ICON_FEMALE;
    }
    if (formTable != NULL && species == formTable[0] && gSpeciesInfo[base].genderRatio == MON_MALE)
    {
        for (u32 i = 1; formTable[i] != FORM_SPECIES_END; i++)
        {
            if (IsDexGenderSplitForm(base, formTable[i]) && IsDexFormShown(formTable, i))
            {
                return DEX_FORM_ICON_MALE;
            }
        }
    }
    return DEX_FORM_ICON_NONE;
}

static void SetFormIcon(void)
{
    sPokedex->formIcon = GetDexFormIcon();
    if (sPokedex->formIcon != DEX_FORM_ICON_NONE)
    {
        gSprites[sPokedex->formIconSpriteId].oam.tileNum = GetSpriteTileStartByTag(TAG_DEX_FORM_ICONS) + sPokedex->formIcon * FORM_ICON_TILES;
    }
}

static void AddDexForm(enum Species species, u32 index, u32 *count, struct DexForm *form)
{
    u32 genders = HasFemaleDexGfx(species) ? 2 : 1;

    if (index >= *count && index < *count + genders)
    {
        form->species = species;
        form->female = index - *count;
    }
    *count += genders;
}

static u32 GetDexForms(enum Species base, u32 index, struct DexForm *form)
{
    const u16 *formTable = GetSpeciesFormTable(base);
    u32 count = 0;

    AddDexForm(base, index, &count, form);
    if (!SWSH_DEX_FORMS || formTable == NULL)
    {
        return count;
    }

    // Mega and Gigantamax forms come last
    for (u32 wantMega = FALSE; wantMega <= TRUE; wantMega++)
    {
        for (u32 i = 1; formTable[i] != FORM_SPECIES_END; i++)
        {
            if (IsMegaOrGigantamax(formTable[i]) == wantMega && IsDexFormShown(formTable, i))
            {
                AddDexForm(formTable[i], index, &count, form);
            }
        }
    }
    return count;
}

static u32 GetDexFormCount(void)
{
    struct DexForm form;
    u32 natNum = sPokedex->listNatNum[sPokedex->listCursor];

    if (!GetSetPokedexFlag(natNum, FLAG_GET_CAUGHT))
    {
        return 1;
    }
    return GetDexForms(NationalPokedexNumToSpecies(natNum), 0, &form);
}

static void LoadDexForm(void)
{
    struct DexForm form;
    u32 natNum = sPokedex->listNatNum[sPokedex->listCursor];

    GetDexForms(NationalPokedexNumToSpecies(natNum), sPokedex->formIndices[natNum], &form);
    sPokedex->formSpecies = form.species;
    sPokedex->formFemale = form.female;
}

static u32 GetDexMonPersonality(enum Species species)
{
    if (sPokedex->formFemale)
    {
        return MON_FEMALE_PERSONALITY;
    }
    if (species == SPECIES_UNOWN)
    {
        return gSaveBlock2Ptr->pokedex.unownPersonality;
    }
    if (species == SPECIES_SPINDA)
    {
        return gSaveBlock2Ptr->pokedex.spindaPersonality;
    }
    return MON_DEFAULT_PERSONALITY;
}

static s32 GetMonSpriteX(void)
{
    return MON_X + MON_HABITAT_SLIDE_X * (BLEND_MAX - sPokedex->monAlpha) / BLEND_MAX;
}

static s32 GetMonSpriteY(void)
{
    if (sPokedex->page == DEX_PAGE_HABITAT && sPokedex->habitatReturnPage == DEX_PAGE_ENTRY)
    {
        return MON_ENTRY_Y;
    }
    return MON_LIST_Y - (MON_LIST_Y - MON_ENTRY_Y) * sPokedex->bg3X / BG3_SLIDE_DISTANCE;
}

static void DestroyMonSprite(void)
{
    if (sPokedex->monSpriteId == SPRITE_NONE)
    {
        return;
    }

    StopPokemonAnimationDelayTask();
    DestroySpriteAndFreeResources(&gSprites[sPokedex->monSpriteId]);
    if (SWSH_DEX_MON_SHADOW)
    {
        DestroyMonShadowSprite(sPokedex->monShadowSpriteId);
    }
    sPokedex->monSpriteId = SPRITE_NONE;
}

#define sSpecies    data[0]
#define sDontFlip   data[1]
#define sPlayCry    data[2]
#define sSkipAnim   data[3]

static void SpriteCB_DexMon(struct Sprite *sprite)
{
    if (!gPaletteFade.active)
    {
        if (sprite->sPlayCry)
        {
            StopCryAndClearCrySongs();
            PlayCry_Normal(sprite->sSpecies, 0);
            sprite->sPlayCry = FALSE;
        }
        if (sprite->sSkipAnim)
        {
            sprite->callback = SpriteCallbackDummy;
            return;
        }
        sprite->sDontFlip = TRUE;
        PokemonSummaryDoMonAnimation(sprite, sprite->sSpecies, FALSE);
    }
}

static void UpdateMonSprite(void)
{
    sPokedex->monStale = FALSE;
    DestroyMonSprite();
    if (!IsListIndexSeen(sPokedex->listCursor))
    {
        return;
    }

    LoadDexForm();
    enum Species species = sPokedex->formSpecies;
    u32 personality = GetDexMonPersonality(species);
    HandleLoadSpecialPokePic(TRUE, MonSpritesGfxManager_GetSpritePtr(MON_SPR_GFX_MANAGER_A, B_POSITION_OPPONENT_LEFT), species, personality);
    LoadSpritePaletteWithTag(GetMonSpritePalFromSpeciesAndPersonality(species, FALSE, personality), species);
    SetMultiuseSpriteTemplateToPokemon(species, B_POSITION_OPPONENT_LEFT);
    sPokedex->monSpriteId = CreateSprite(&gMultiuseSpriteTemplate, GetMonSpriteX(), GetMonSpriteY(), SUBPRIORITY_MON);
    FreeSpriteOamMatrix(&gSprites[sPokedex->monSpriteId]);
    gSprites[sPokedex->monSpriteId].sSpecies = species;
    gSprites[sPokedex->monSpriteId].sPlayCry = TRUE;
    gSprites[sPokedex->monSpriteId].sSkipAnim = !sPokedex->monAnimPending;
    gSprites[sPokedex->monSpriteId].callback = SpriteCB_DexMon;
    gSprites[sPokedex->monSpriteId].oam.priority = MON_SPRITE_PRIORITY;
    gSprites[sPokedex->monSpriteId].invisible = (sPokedex->monAlpha == 0);
    if (SWSH_DEX_MON_SHADOW)
    {
        sPokedex->monShadowSpriteId = CreateMonShadowSprite(sPokedex->monSpriteId, FALSE);
    }
    sPokedex->monAnimTimer = 0;
    sPokedex->monAnimPending = FALSE;
}

static void RunMonIdleTimer(void)
{
    if (sPokedex->monSpriteId == SPRITE_NONE)
    {
        return;
    }

    struct Sprite *mon = &gSprites[sPokedex->monSpriteId];
    if (mon->callback == SpriteCallbackDummy)
    {
        sPokedex->monAnimTimer++;
    }

    if (sPokedex->monAnimTimer > SWSH_DEX_MON_IDLE_ANIMS_FRAMES)
    {
        for (u32 i = 1; i < ARRAY_COUNT(mon->data); i++)
            mon->data[i] = 0;
        mon->sSpecies = sPokedex->formSpecies;
        mon->callback = SpriteCB_DexMon;
        sPokedex->monAnimTimer = 0;
    }
}

#undef sSpecies
#undef sDontFlip
#undef sPlayCry
#undef sSkipAnim

static u32 GetSlideDuration(void)
{
    if (!gComfyAnims[sPokedex->cursorAnimId].completed)
    {
        return (gMain.heldKeys & (DPAD_UP | DPAD_DOWN)) ? SLIDE_FRAMES_HELD : SLIDE_FRAMES_INTERRUPT;
    }
    return SLIDE_FRAMES;
}

static void SlideCursorTo(u32 y, u32 durationFrames)
{
    struct ComfyAnim *cursorAnim = &gComfyAnims[sPokedex->cursorAnimId];

    InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = cursorAnim->position,
        .to = Q_24_8(y),
        .durationFrames = durationFrames,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    }, cursorAnim);
}

static void SnapCursorTo(u32 y)
{
    InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = Q_24_8(y),
        .to = Q_24_8(y),
        .durationFrames = 1,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    }, &gComfyAnims[sPokedex->cursorAnimId]);
}

static void SlideScrollThumb(u32 durationFrames)
{
    struct ComfyAnim *thumbAnim = &gComfyAnims[sPokedex->scrollThumbAnimId];

    if (sPokedex->listCount > LIST_ROWS_SHOWN)
    {
        InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
            .from = thumbAnim->position,
            .to = Q_24_8(ScrollThumb_Offset(sPokedex->listCount, sPokedex->listCursor)),
            .durationFrames = durationFrames,
            .easingFunc = ComfyAnimEasing_EaseOutCubic,
        }, thumbAnim);
    }
}

static void SlideListSprites(void)
{
    u32 durationFrames = GetSlideDuration();

    SlideCursorTo(LIST_ROW_CENTER_Y(sPokedex->listCursor - sPokedex->listScroll), durationFrames);
    SlideScrollThumb(durationFrames);
}

static u32 GetListIndex(u32 natNum)
{
    for (u32 i = 0; i < sPokedex->listCount; i++)
    {
        if (sPokedex->listNatNum[i] == natNum)
        {
            return i;
        }
    }
    return 0;
}

static void SeekListTo(u32 index)
{
    u32 top = 0;

    if (sPokedex->listCount > LIST_ROWS_SHOWN && index > LIST_ROWS_SHOWN / 2)
    {
        top = min(index - LIST_ROWS_SHOWN / 2, sPokedex->listCount - LIST_ROWS_SHOWN);
    }

    sPokedex->listScroll = top;
    sPokedex->listCursor = index;
    sPokedex->bg1PrintStep = 0;
}

static void MoveListCursor(s32 delta, bool32 allowWrap)
{
    u32 oldCursor = sPokedex->listCursor;
    u32 oldScroll = sPokedex->listScroll;
    u32 lastIndex = sPokedex->listCount - 1;
    s32 target = (s32)oldCursor + delta;
    u32 index;

    if (target < 0)
    {
        index = (allowWrap && oldCursor == 0) ? lastIndex : 0;
    }
    else if (target > (s32)lastIndex)
    {
        index = (allowWrap && oldCursor == lastIndex) ? 0 : lastIndex;
    }
    else
    {
        index = target;
    }

    if (index == oldCursor)
    {
        return;
    }

    SeekListTo(index);

    if (sPokedex->listStale)
    {
        PrintAll();
        sPokedex->listStale = FALSE;
    }
    else if (sPokedex->listScroll == oldScroll + 1)
    {
        ScrollWindow(WIN_LIST, LIST_SHIFT_UP, LIST_ROW_HEIGHT, PIXEL_FILL(0));
        PrintRow(LIST_ROWS_SHOWN - 1);
    }
    else if (sPokedex->listScroll + 1 == oldScroll)
    {
        ScrollWindow(WIN_LIST, LIST_SHIFT_DOWN, LIST_ROW_HEIGHT, PIXEL_FILL(0));
        PrintRow(0);
    }
    else if (sPokedex->listScroll != oldScroll)
    {
        PrintAll();
    }

    if (oldCursor >= sPokedex->listScroll && oldCursor < sPokedex->listScroll + LIST_ROWS_SHOWN)
    {
        PrintRow(oldCursor - sPokedex->listScroll);
    }
    PrintRow(sPokedex->listCursor - sPokedex->listScroll);
    CopyWindowToVram(WIN_LIST, COPYWIN_GFX);
    SlideListSprites();
    sPokedex->monStale = TRUE;
    sPokedex->monAnimPending = TRUE;
}

static void StartEntryReprint(bool32 held)
{
    sPokedex->bg1PrintStep = 0;
    sPokedex->bg1Stale = TRUE;
    sPokedex->entryInPlace = held;
    if (!held)
    {
        sPokedex->monStale = TRUE;
    }
}

static void MoveEntryCursor(s32 delta, bool32 held)
{
    if (held && sPokedex->bg1Stale)
    {
        return;
    }

    for (s32 index = (s32)sPokedex->listCursor + delta; index >= 0 && index < sPokedex->listCount; index += delta)
    {
        if (IsListIndexSeen(index))
        {
            ClearEntryKeepStatic();
            SeekListTo(index);
            LoadDexForm();
            SlideListSprites();
            NudgeArrow(delta < 0 ? DEX_ARROW_UP : DEX_ARROW_DOWN);
            sPokedex->monAnimPending = TRUE;
            StartEntryReprint(held);
            return;
        }
    }
}

static void MoveEntryForm(s32 delta, bool32 held)
{
    if (held && sPokedex->bg1Stale)
    {
        return;
    }

    s32 count = GetDexFormCount();
    if (count < 2)
    {
        return;
    }

    u32 natNum = sPokedex->listNatNum[sPokedex->listCursor];
    enum Species oldSpecies = sPokedex->formSpecies;

    sPokedex->formIndices[natNum] = (sPokedex->formIndices[natNum] + count + delta) % count;
    LoadDexForm();
    if (held)
    {
        ClearEntryKeepStatic();
    }
    else
    {
        bool32 categoryChanged = FALSE;
        bool32 idle = (sPokedex->bg1Alpha == BLEND_MAX && !sPokedex->bg1Stale);
        u32 mask = 0;
        u32 newCount = (GetSpeciesType(sPokedex->formSpecies, 0) == GetSpeciesType(sPokedex->formSpecies, 1)) ? 1 : TYPE_ICON_COUNT;
        enum DexFormIcon newIcon = GetDexFormIcon();

        if (GetSetPokedexFlag(natNum, FLAG_GET_CAUGHT))
        {
            categoryChanged = StringCompare(GetSpeciesCategory(oldSpecies), GetSpeciesCategory(sPokedex->formSpecies)) != 0;
        }
        for (u32 i = 0; i < min(newCount, sPokedex->typeIconCount); i++)
        {
            if (GetSpeciesType(oldSpecies, i) == GetSpeciesType(sPokedex->formSpecies, i))
            {
                mask |= 1 << i;
            }
        }
        if (newIcon == sPokedex->formIcon && newIcon != DEX_FORM_ICON_NONE)
        {
            mask |= ENTRY_PERSIST_FORM_ICON;
        }
        if (!idle)
        {
            mask &= sPokedex->entryPersistMask;
        }

        if (!categoryChanged && (idle || sPokedex->entryKeepStatic))
        {
            sPokedex->entryKeepStatic = TRUE;
        }
        else
        {
            ClearEntryKeepStatic();
        }
        SetEntryPersistMask(mask);
    }
    NudgeArrow(delta < 0 ? DEX_ARROW_LEFT : DEX_ARROW_RIGHT);
    StartEntryReprint(held);
}

static void PrintTopBar(void)
{
    const u8 *sortStr = sSortRows[GetActiveSortRow()].label;
    u32 sortFont = GetFontIdToFit(sortStr, FONT_NARROW, 0, WIN_LIST_SORT_TYPE_WIDTH * TILE_WIDTH);
    bool32 national = (gSaveBlock2Ptr->pokedex.mode == DEX_MODE_NATIONAL);
    u32 caught = national ? GetNationalPokedexCount(FLAG_GET_CAUGHT) : GetHoennPokedexCount(FLAG_GET_CAUGHT);
    u32 seen = national ? GetNationalPokedexCount(FLAG_GET_SEEN) : GetHoennPokedexCount(FLAG_GET_SEEN);

    for (u32 i = WIN_LIST_SORT_TYPE; i < sPageWindows[DEX_PAGE_LIST].end; i++)
    {
        FillWindowPixelBuffer(i, PIXEL_FILL(0));
    }

    PrintDexText(WIN_LIST_SORT_TYPE, sortFont, GetStringCenterAlignXOffset(sortFont, sortStr, WIN_LIST_SORT_TYPE_WIDTH * TILE_WIDTH),
                 LIST_TOP_BAR_TEXT_Y, COLORID_LIST_SORT_TYPE, sortStr);

    BlitCaughtBall(WIN_LIST_CAUGHT_SEEN_NUM, BALL_CAUGHT_COLOR, CAUGHT_BALL_X, LIST_TOP_BAR_TEXT_Y);
    BlitCaughtBall(WIN_LIST_CAUGHT_SEEN_NUM, BALL_SEEN_HOVER, SEEN_BALL_X, LIST_TOP_BAR_TEXT_Y);
    PrintCount(WIN_LIST_CAUGHT_SEEN_NUM, CAUGHT_NUM_X, caught);
    PrintCount(WIN_LIST_CAUGHT_SEEN_NUM, SEEN_NUM_X, seen);

    PrintDexText(WIN_LIST_REGION, FONT_NARROW, 0, LIST_TOP_BAR_TEXT_Y, COLORID_LIST_REGION,
                 national ? COMPOUND_STRING("NATIONAL") : GetExpandedPlaceholder(PLACEHOLDER_ID_REGION));

    for (u32 i = WIN_LIST_SORT_TYPE; i < sPageWindows[DEX_PAGE_LIST].end; i++)
    {
        CopyWindowToVram(i, COPYWIN_GFX);
    }
}

static void PrintEntryCategory(enum Species species, bool32 caught)
{
    StringCopy(gStringVar4, caught ? GetSpeciesCategory(species) : COMPOUND_STRING("?????"));
    StringAppend(gStringVar4, COMPOUND_STRING(" Pokémon"));
    PrintDexText(WIN_ENTRY_CATEGORY, FONT_SHORT_NARROW, GetStringCenterAlignXOffset(FONT_SHORT_NARROW, gStringVar4, WIN_ENTRY_CATEGORY_WIDTH * TILE_WIDTH),
                 ENTRY_CATEGORY_Y, COLORID_ENTRY_LABEL, gStringVar4);
}

static void PrintEntryMeasurement(u32 x, u32 span, const u8 *str)
{
    PrintDexText(WIN_ENTRY_STATS, FONT_SHORT_NARROW, x + GetStringCenterAlignXOffset(FONT_SHORT_NARROW, str, span),
                 ENTRY_STATS_ROW_Y, COLORID_ENTRY_MAIN, str);
}

static void PrintEntryStats(enum Species species, bool32 caught)
{
    if (caught && GetSpeciesHeight(species) != 0)
    {
        FormatHeight(gStringVar4, species);
        PrintEntryMeasurement(ENTRY_HEIGHT_X, ENTRY_HEIGHT_SPAN, gStringVar4);
    }
    else
    {
        PrintEntryMeasurement(ENTRY_HEIGHT_X, ENTRY_HEIGHT_SPAN, COMPOUND_STRING("??'?”"));
    }

    if (caught && GetSpeciesWeight(species) != 0)
    {
        FormatWeight(gStringVar4, species);
        PrintEntryMeasurement(ENTRY_WEIGHT_X, ENTRY_WEIGHT_SPAN, gStringVar4);
    }
    else
    {
        PrintEntryMeasurement(ENTRY_WEIGHT_X, ENTRY_WEIGHT_SPAN, COMPOUND_STRING("???{CLEAR 1}lb"));
    }
}

static void PrintEntryDescription(enum Species species, u32 line)
{
    const u8 *desc = GetSpeciesPokedexDescription(species);
    u32 x = GetStringCenterAlignXOffset(FONT_SHORT_NARROW, desc, WIN_ENTRY_DESCRIPTION_WIDTH * TILE_WIDTH);
    u32 y = ENTRY_DESC_Y + line * (GetFontAttribute(FONT_SHORT_NARROW, FONTATTR_MAX_LETTER_HEIGHT) + ENTRY_DESC_LINE_SPACING);
    u8 *dst = gStringVar4;

    for (u32 i = 0; i < line; desc++)
    {
        if (*desc == CHAR_NEWLINE)
        {
            i++;
        }
    }
    while (*desc != EOS && *desc != CHAR_NEWLINE)
        *dst++ = *desc++;
    *dst = EOS;

    PrintDexText(WIN_ENTRY_DESCRIPTION, FONT_SHORT_NARROW, x, y, COLORID_ENTRY_MAIN, gStringVar4);
}

static u32 GetEntryDescriptionLines(void)
{
    u32 natNum = sPokedex->listNatNum[sPokedex->listCursor];
    u32 lines = 1;

    if (!GetSetPokedexFlag(natNum, FLAG_GET_CAUGHT))
    {
        return 0;
    }
    for (const u8 *desc = GetSpeciesPokedexDescription(sPokedex->formSpecies); *desc != EOS; desc++)
    {
        if (*desc == CHAR_NEWLINE)
        {
            lines++;
        }
    }
    return lines;
}

static bool32 IsEntryStaticWindow(u32 windowId)
{
    return sPokedex->entryKeepStatic && sWindowTemplates[windowId].bg == 0;
}

static void PrintEntryPageStep(u32 step)
{
    u32 natNum = sPokedex->listNatNum[sPokedex->listCursor];
    enum Species species = sPokedex->formSpecies;
    bool32 caught = GetSetPokedexFlag(natNum, FLAG_GET_CAUGHT);

    switch (step)
    {
    case ENTRY_PRINT_HEADER:
    {
        const u8 *name = GetSpeciesName(species);

        for (u32 i = sPageWindows[DEX_PAGE_ENTRY].first; i < sPageWindows[DEX_PAGE_ENTRY].end; i++)
        {
            if (!IsEntryStaticWindow(i))
            {
                FillWindowPixelBuffer(i, PIXEL_FILL(0));
            }
        }

        if (!sPokedex->entryKeepStatic)
        {
            PrintDexNumber(WIN_ENTRY_HEADER, ENTRY_INDEX_X, ENTRY_TEXT_Y, COLORID_ENTRY_INDEX, natNum);
            PrintDexText(WIN_ENTRY_HEADER, GetFontIdToFit(name, FONT_NARROW, 0, ENTRY_NAME_FIT_WIDTH), ENTRY_NAME_X, ENTRY_TEXT_Y, COLORID_ENTRY_NAME, name);
            BlitCaughtBall(WIN_ENTRY_HEADER, caught ? BALL_CAUGHT_HOVER : BALL_SEEN_HOVER, ENTRY_BALL_X, ENTRY_BALL_Y);
            PrintEntryCategory(species, caught);
        }
        break;
    }
    case ENTRY_PRINT_STATS:
        PrintEntryStats(species, caught);
        break;
    default:
        PrintEntryDescription(species, step - ENTRY_PRINT_DESCRIPTION);
        break;
    }
}

static void PrintHabitatUnknown(void)
{
    const u8 *str = COMPOUND_STRING("Habitat Unknown");

    FillWindowPixelBuffer(WIN_HABITAT_POPUP, PIXEL_FILL(0));
    if (HabitatViewHasLocations(HABITAT_VIEW_ROUTES) || HabitatViewHasLocations(HABITAT_VIEW_LANDMARKS))
    {
        FillWindowPixelBuffer(WIN_HABITAT_UNKNOWN, PIXEL_FILL(0));
        return;
    }

    CopyToWindowPixelBuffer(WIN_HABITAT_UNKNOWN, sHabitatUnknown_Gfx, 0, 0);
    PrintDexText(WIN_HABITAT_UNKNOWN, FONT_SHORT_NARROW, GetStringCenterAlignXOffset(FONT_SHORT_NARROW, str, WIN_HABITAT_UNKNOWN_WIDTH * TILE_WIDTH),
                 HABITAT_UNKNOWN_TEXT_Y, COLORID_HABITAT_UNKNOWN, str);
}

static u32 GetBg1PagePrintSteps(enum DexPage page)
{
    switch (page)
    {
    case DEX_PAGE_LIST:
        return DIV_ROUND_UP(LIST_ROWS_SHOWN, LIST_ROWS_PER_PRINT);
    case DEX_PAGE_ENTRY:
        return ENTRY_PRINT_DESCRIPTION + GetEntryDescriptionLines();
    case DEX_PAGE_HABITAT:
        return HABITAT_PRINT_STEP_COUNT;
    default:
        return 0;
    }
}

static bool32 IsBg1PagePrinted(enum DexPage page)
{
    return sPokedex->bg1PrintStep >= GetBg1PagePrintSteps(page);
}

static void PrintBg1PageStep(enum DexPage page)
{
    u32 step = sPokedex->bg1PrintStep++;

    if (page == DEX_PAGE_ENTRY)
    {
        PrintEntryPageStep(step);
        return;
    }
    if (page == DEX_PAGE_HABITAT)
    {
        PrintHabitatUnknown();
        return;
    }

    for (u32 row = step * LIST_ROWS_PER_PRINT; row < min((step + 1) * LIST_ROWS_PER_PRINT, LIST_ROWS_SHOWN); row++)
    {
        PrintRow(row);
    }
}

static void LoadBg2Page(enum DexPage page)
{
    sPokedex->bg2Page = page;
    if (page == DEX_PAGE_HABITAT)
    {
        // region map has no prompt bar, copies it to BG2 during transition
        CpuFill16(0, sPokedex->bg2TilemapBuffer, sizeof(sPokedex->bg2TilemapBuffer));
        CopyToBgTilemapBufferRect(2, &sPokedex->bg3TilemapBuffer[0][PROMPT_BAR_TILE_Y * TILEMAP_TILE_WIDTH],
                                  0, PROMPT_BAR_TILE_Y, TILEMAP_TILE_WIDTH, PROMPT_BAR_TILE_HEIGHT);
    }
    else
    {
        DecompressDataWithHeaderWram(sBg2Tilemaps[page], sPokedex->bg2TilemapBuffer);
    }
    sPokedex->bg2Alpha = 0;
    ScheduleBgCopyTilemapToVram(2);
}

static void LoadHabitatMapGfx(void)
{
    const struct RegionMapInfo *regionMap = &gRegionMapInfos[GetRegionMapType(gMapHeader.regionMapSectionId)];

    DecompressDataWithHeaderVram(regionMap->dexMapGfx, (void *)BG_CHAR_ADDR(HABITAT_CHAR_BASE));
    DecompressDataWithHeaderVram(regionMap->dexMapTilemap, (void *)BG_SCREEN_ADDR(HABITAT_TILEMAP_BASE));
    LoadPalette(regionMap->dexMapPalette, BG_PLTT_ID(HABITAT_MAP_PAL_NUM), regionMap->dexMapPaletteSize);
}

static void LoadBg3Gfx(bool32 habitat)
{
    // separate map bases to swap BG3 in one BGCNT write, once its data is in VRAM
    sPokedex->bg3Habitat = habitat;
    if (habitat)
    {
        SetBgAttribute(3, BG_ATTR_CHARBASEINDEX, HABITAT_CHAR_BASE);
        SetBgAttribute(3, BG_ATTR_MAPBASEINDEX, HABITAT_TILEMAP_BASE);
        SetBgAttribute(3, BG_ATTR_PALETTEMODE, 1);
    }
    else
    {
        SetBgAttribute(3, BG_ATTR_CHARBASEINDEX, GFX_CHAR_BASE);
        SetBgAttribute(3, BG_ATTR_MAPBASEINDEX, SLIDE_TILEMAP_BASE);
        SetBgAttribute(3, BG_ATTR_PALETTEMODE, 0);
    }
    ShowBg(3);
}

static void UpdateBg2Fade(enum DexPage page)
{
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    if (sPokedex->bg2Page != page)
    {
        if (sPokedex->bg2Page != DEX_PAGE_HABITAT && sPokedex->bg2Alpha > 0)
            sPokedex->bg2Alpha -= min(BLEND_STEP, sPokedex->bg2Alpha);
        else
            LoadBg2Page(page);
    }
    else if (page == DEX_PAGE_HABITAT)
    {
        sPokedex->bg2Alpha = BLEND_MAX;
    }
    else if (sPokedex->bg2Alpha < BLEND_MAX)
    {
        sPokedex->bg2Alpha += min(BLEND_STEP, BLEND_MAX - sPokedex->bg2Alpha);
    }

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sPokedex->bg2Alpha, BLEND_MAX - sPokedex->bg2Alpha));
}

static void UpdateBg3Whiteout(bool32 wantHabitat)
{
    if (sPokedex->bg3Habitat != wantHabitat)
    {
        if (sPokedex->bg3White < BLEND_MAX)
            sPokedex->bg3White += min(BLEND_STEP, BLEND_MAX - sPokedex->bg3White);
        else if (sPokedex->bg3X == 0)
            LoadBg3Gfx(wantHabitat);
    }
    else
    {
        sPokedex->bg3White -= min(BLEND_STEP, sPokedex->bg3White);
    }

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_LIGHTEN);
    SetGpuReg(REG_OFFSET_BLDY, sPokedex->bg3White);
}

static void UpdateBg1Fade(bool32 show)
{
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN1_ON);
    if (show && sPokedex->bg1Alpha < BLEND_MAX)
    {
        if (sPokedex->bg1Alpha == 0)
        {
            ShowBg(1);
            if (!sPokedex->entryKeepStatic)
            {
                SetBg0PageWindows(TRUE);
            }
        }
        sPokedex->bg1Alpha += min(LIST_FADE_STEP, BLEND_MAX - sPokedex->bg1Alpha);
        if (sPokedex->bg1Alpha == BLEND_MAX)
        {
            ClearEntryKeepStatic();
        }
    }
    else if (!show)
    {
        sPokedex->bg1Alpha -= min(LIST_FADE_STEP, sPokedex->bg1Alpha);
        if (sPokedex->bg1Alpha == 0)
        {
            ChangeBgX(1, 0, BG_COORD_SET);
            ChangeBgY(1, 0, BG_COORD_SET);
            HideBg(1);
            if (!sPokedex->entryKeepStatic)
            {
                SetBg0PageWindows(FALSE);
            }
        }
    }

    UpdateTypeIconVisibility();
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG1 | (sPokedex->entryKeepStatic ? 0 : BLDCNT_TGT1_BG0)
                               | BLDCNT_EFFECT_BLEND
                               | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sPokedex->bg1Alpha, BLEND_MAX - sPokedex->bg1Alpha));
}

static void UpdateSpriteFade(bool32 show)
{
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
    if (show)
    {
        sPokedex->spriteAlpha += min(LIST_FADE_STEP, BLEND_MAX - sPokedex->spriteAlpha);
    }
    else
    {
        sPokedex->spriteAlpha -= min(LIST_FADE_STEP, sPokedex->spriteAlpha);
    }

    gSprites[sPokedex->cursorSpriteId].invisible = (sPokedex->spriteAlpha == 0);
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_OBJ | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sPokedex->spriteAlpha, BLEND_MAX - sPokedex->spriteAlpha));
}

static void UpdateMonFade(bool32 show)
{
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
    if (show)
    {
        sPokedex->monAlpha += min(LIST_FADE_STEP, BLEND_MAX - sPokedex->monAlpha);
    }
    else
    {
        sPokedex->monAlpha -= min(LIST_FADE_STEP, sPokedex->monAlpha);
    }

    if (sPokedex->monSpriteId != SPRITE_NONE)
    {
        gSprites[sPokedex->monSpriteId].x = GetMonSpriteX();
        gSprites[sPokedex->monSpriteId].invisible = (sPokedex->monAlpha == 0);
    }
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_OBJ | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sPokedex->monAlpha, BLEND_MAX - sPokedex->monAlpha));
}

static void SetEntryArrows(void)
{
    bool32 hasForms = (GetDexFormCount() > 1);

    sPokedex->entryArrows[DEX_ARROW_UP] = (sPokedex->listCursor > 0);
    sPokedex->entryArrows[DEX_ARROW_DOWN] = (sPokedex->listCursor < sPokedex->listCount - 1);
    sPokedex->entryArrows[DEX_ARROW_LEFT] = hasForms;
    sPokedex->entryArrows[DEX_ARROW_RIGHT] = hasForms;
    if (hasForms != sPokedex->promptHasForms)
    {
        sPokedex->promptStale = TRUE;
    }
}

static void SetBg1PageWindows(enum DexPage page)
{
    for (u32 i = sPageWindows[sPokedex->bg1Page].first; i < sPageWindows[sPokedex->bg1Page].end; i++)
    {
        if (sWindowTemplates[i].bg != 0)
        {
            ClearWindowTilemap(i);
        }
    }

    if (page == DEX_PAGE_ENTRY)
    {
        SetTypeIcons(sPokedex->formSpecies);
        SetFormIcon();
        SetEntryArrows();
    }

    for (u32 i = sPageWindows[page].first; i < sPageWindows[page].end; i++)
    {
        if (sWindowTemplates[i].bg != 0)
        {
            PutWindowTilemap(i);
        }
        if (!IsEntryStaticWindow(i))
        {
            CopyWindowToVram(i, COPYWIN_GFX);
        }
    }

    CopyBgTilemapBufferToVram(1);
    sPokedex->bg1Page = page;
    sPokedex->bg1Stale = FALSE;
    sPokedex->entryInPlace = FALSE;
}

static bool32 HabitatTableHasSpecies(const struct WildPokemonInfo *info, enum Species species, u32 size)
{
    if (info == NULL)
    {
        return FALSE;
    }

    for (u32 i = 0; i < size; i++)
    {
        if (info->wildPokemon[i].species == species)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static void SetHabitatLocation(u32 mapGroup, u32 mapNum, u32 types, u32 times)
{
    const struct MapHeader *header = Overworld_GetMapHeaderByGroupAndId(mapGroup, mapNum);
    u32 mapSec = header->regionMapSectionId;

    if (header->mapType == MAP_TYPE_UNDERWATER)
    {
        mapSec = CorrectSpecialMapSecId(mapSec);
        if (types & HABITAT_FLAG_SURF)
        {
            types = (types & ~HABITAT_FLAG_SURF) | HABITAT_FLAG_DIVE;
        }
    }
    sPokedex->habitatFlags[mapSec] |= types;
    sPokedex->habitatTimes[mapSec] |= times;
}

static bool32 IsHabitatLandmarkOverride(u32 mapSec)
{
    for (u32 i = 0; i < ARRAY_COUNT(sHabitatLandmarkOverrides); i++)
    {
        if (mapSec == sHabitatLandmarkOverrides[i])
        {
            return TRUE;
        }
    }
    return FALSE;
}

static bool32 IsHabitatLandmarkHidden(u32 mapSec)
{
    for (u32 i = 0; i < ARRAY_COUNT(sMovingMapSections); i++)
    {
        if (mapSec == sMovingMapSections[i])
        {
            return TRUE;
        }
    }
    for (u32 i = 0; sLandmarkData[i][0] != MAPSEC_NONE; i++)
    {
        if (mapSec == sLandmarkData[i][0] && !FlagGet(sLandmarkData[i][1]))
        {
            return TRUE;
        }
    }
    return FALSE;
}

static void ClassifyHabitatLocations(void)
{
    for (u32 y = 0; y < DISPLAY_TILE_HEIGHT; y++)
    {
        for (u32 x = 0; x < DISPLAY_TILE_WIDTH; x++)
        {
            u32 mapSec = GetRegionMapSecIdAt(x, y);

            if (mapSec < MAPSEC_NONE && sPokedex->habitatFlags[mapSec] != 0 && !IsHabitatLandmarkOverride(mapSec))
            {
                sPokedex->habitatFlags[mapSec] |= HABITAT_FLAG_ROUTE;
            }
        }
    }

    for (u32 mapSec = 0; mapSec < MAPSEC_NONE; mapSec++)
    {
        if (sPokedex->habitatFlags[mapSec] == 0 || (sPokedex->habitatFlags[mapSec] & HABITAT_FLAG_ROUTE))
        {
            continue;
        }
        if (IsHabitatLandmarkHidden(mapSec))
        {
            sPokedex->habitatFlags[mapSec] = 0;
        }
        else
        {
            sPokedex->habitatFlags[mapSec] |= HABITAT_FLAG_LANDMARK;
        }
    }
}

static const struct WildPokemonInfo *GetHabitatTable(const struct WildPokemonInfo *info, const struct WildPokemonInfo *fallback)
{
    if (info == NULL && OW_TIME_OF_DAY_ENCOUNTERS && !OW_TIME_OF_DAY_DISABLE_FALLBACK)
    {
        return fallback;
    }
    return info;
}

static u32 GetHabitatEncounterTypes(u32 headerId, enum Species species, enum TimeOfDay timeOfDay)
{
    const struct WildEncounterTypes *tables = &gWildMonHeaders[headerId].encounterTypes[timeOfDay];
    const struct WildEncounterTypes *fallback = &gWildMonHeaders[headerId].encounterTypes[OW_TIME_OF_DAY_FALLBACK];
    u32 types = 0;

    if (HabitatTableHasSpecies(GetHabitatTable(tables->landMonsInfo, fallback->landMonsInfo), species, NUM_LAND_MONS_ENCOUNTER_SLOTS))
    {
        types |= HABITAT_FLAG_WALK;
    }
    if (HabitatTableHasSpecies(GetHabitatTable(tables->waterMonsInfo, fallback->waterMonsInfo), species, NUM_WATER_MONS_ENCOUNTER_SLOTS))
    {
        types |= HABITAT_FLAG_SURF;
    }
    if (HabitatTableHasSpecies(GetHabitatTable(tables->fishingMonsInfo, fallback->fishingMonsInfo), species, NUM_FISHING_MONS_ENCOUNTER_SLOTS))
    {
        types |= HABITAT_FLAG_FISH;
    }
    if (HabitatTableHasSpecies(GetHabitatTable(tables->rockSmashMonsInfo, fallback->rockSmashMonsInfo), species, NUM_ROCK_SMASH_MONS_ENCOUNTER_SLOTS))
    {
        types |= HABITAT_FLAG_ROCK_SMASH;
    }
    return types;
}

static bool32 IsHabitatTimeSlotEmpty(const struct WildEncounterTypes *tables)
{
    return tables->landMonsInfo == NULL && tables->waterMonsInfo == NULL
        && tables->fishingMonsInfo == NULL && tables->rockSmashMonsInfo == NULL;
}

static void BuildHabitatData(enum Species species)
{
    memset(sPokedex->habitatFlags, 0, sizeof(sPokedex->habitatFlags));
    memset(sPokedex->habitatTimes, 0, sizeof(sPokedex->habitatTimes));
    for (u32 i = 0; i < ARRAY_COUNT(sSpeciesHiddenFromHabitat); i++)
    {
        if (sSpeciesHiddenFromHabitat[i] == species)
        {
            return;
        }
    }

    enum RegionMapType currentRegionMapType = GetRegionMapType(gMapHeader.regionMapSectionId);
    u32 alteringCaveCounter = 0;
    u32 alteringCaveId = VarGet(VAR_ALTERING_CAVE_WILD_SET);

    if (alteringCaveId >= NUM_ALTERING_CAVE_TABLES)
    {
        alteringCaveId = 0;
    }

    for (u32 i = 0; sFeebasData[i][0] != NUM_SPECIES; i++)
    {
        if (species == sFeebasData[i][0])
        {
            SetHabitatLocation(sFeebasData[i][1], sFeebasData[i][2], HABITAT_FLAG_FISH, HABITAT_TIMES_ALL);
        }
    }

    for (u32 i = 0; gWildMonHeaders[i].mapGroup != MAP_GROUP(MAP_UNDEFINED); i++)
    {
        u32 headerSectionId = Overworld_GetMapHeaderByGroupAndId(gWildMonHeaders[i].mapGroup, gWildMonHeaders[i].mapNum)->regionMapSectionId;

        if (GetRegionMapType(headerSectionId) != currentRegionMapType)
        {
            continue;
        }

        if (headerSectionId == MAPSEC_ALTERING_CAVE)
        {
            alteringCaveCounter++;
            if (alteringCaveCounter != alteringCaveId + 1)
            {
                continue;
            }
        }

        u32 types = 0;
        u32 times = 0;

        if (!OW_TIME_OF_DAY_ENCOUNTERS)
        {
            types = GetHabitatEncounterTypes(i, species, TIME_OF_DAY_DEFAULT);
            if (types != 0)
            {
                times = HABITAT_TIMES_ALL;
            }
        }
        else
        {
            u32 fallbackTypes = GetHabitatEncounterTypes(i, species, OW_TIME_OF_DAY_FALLBACK);

            for (enum TimeOfDay timeOfDay = 0; timeOfDay < TIMES_OF_DAY_COUNT; timeOfDay++)
            {
                enum TimeOfDay slot = GenConfigTimeOfDay(timeOfDay);
                u32 slotTypes;

                if (slot == OW_TIME_OF_DAY_FALLBACK)
                {
                    slotTypes = fallbackTypes;
                }
                else if (IsHabitatTimeSlotEmpty(&gWildMonHeaders[i].encounterTypes[slot]))
                {
                    slotTypes = OW_TIME_OF_DAY_DISABLE_FALLBACK ? 0 : fallbackTypes;
                }
                else
                {
                    slotTypes = GetHabitatEncounterTypes(i, species, slot);
                }
                if (slotTypes != 0)
                {
                    types |= slotTypes;
                    times |= 1 << timeOfDay;
                }
            }
        }
        if (types != 0)
        {
            SetHabitatLocation(gWildMonHeaders[i].mapGroup, gWildMonHeaders[i].mapNum, types, times);
        }
    }

    for (u32 i = 0; i < ROAMER_COUNT; i++)
    {
        struct Roamer *roamer = &gSaveBlock1Ptr->roamer[i];
        u8 mapGroup, mapNum;

        if (roamer->species != species || !roamer->active)
        {
            continue;
        }

        GetRoamerLocation(i, &mapGroup, &mapNum);
        for (u32 j = 0; gWildMonHeaders[j].mapGroup != MAP_GROUP(MAP_UNDEFINED); j++)
        {
            if (gWildMonHeaders[j].mapGroup == mapGroup && gWildMonHeaders[j].mapNum == mapNum)
            {
                u32 types = 0;

                for (enum TimeOfDay timeOfDay = 0; timeOfDay < TIMES_OF_DAY_COUNT; timeOfDay++)
                {
                    const struct WildEncounterTypes *tables = &gWildMonHeaders[j].encounterTypes[GenConfigTimeOfDay(timeOfDay)];
                    const struct WildEncounterTypes *fallback = &gWildMonHeaders[j].encounterTypes[OW_TIME_OF_DAY_FALLBACK];

                    if (GetHabitatTable(tables->landMonsInfo, fallback->landMonsInfo) != NULL)
                    {
                        types |= HABITAT_FLAG_WALK;
                    }
                    if (GetHabitatTable(tables->waterMonsInfo, fallback->waterMonsInfo) != NULL)
                    {
                        types |= HABITAT_FLAG_SURF;
                    }
                }
                SetHabitatLocation(mapGroup, mapNum, types, HABITAT_TIMES_ALL);
                break;
            }
        }
    }

    ClassifyHabitatLocations();
}

static bool32 HabitatViewHasLocations(enum HabitatView view)
{
    u32 kind = (view == HABITAT_VIEW_ROUTES) ? HABITAT_FLAG_ROUTE : HABITAT_FLAG_LANDMARK;

    for (u32 i = 0; i < ARRAY_COUNT(sPokedex->habitatFlags); i++)
    {
        if (sPokedex->habitatFlags[i] & kind)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static u32 FindHabitatMarker(u32 mapSec)
{
    u32 i;

    for (i = 0; i < sPokedex->habitatMarkerCount; i++)
    {
        if (sPokedex->habitatMarkers[i].mapSec == mapSec)
        {
            break;
        }
    }
    return i;
}

static u32 GetHabitatCentroidDistance(const struct HabitatMarker *marker, u32 tileX, u32 tileY)
{
    s32 dx = tileX * marker->cellCount - marker->sumX;
    s32 dy = tileY * marker->cellCount - marker->sumY;

    return dx * dx + dy * dy;
}

static void SetHabitatMarkerAnchors(void)
{
    if (sPokedex->habitatView == HABITAT_VIEW_LANDMARKS)
    {
        for (u32 i = 0; i < sPokedex->habitatMarkerCount; i++)
        {
            struct HabitatMarker *marker = &sPokedex->habitatMarkers[i];
            const struct RegionMapLocation *entry = &gRegionMapEntries[marker->mapSec];

            marker->anchorX = (entry->x + HABITAT_GRID_TILE_X) * TILE_WIDTH + entry->width * TILE_WIDTH / 2;
            marker->anchorY = (entry->y + HABITAT_GRID_TILE_Y + HABITAT_MAP_TILE_SHIFT_Y) * TILE_HEIGHT + entry->height * TILE_HEIGHT / 2;
        }
        return;
    }

    for (u32 y = HABITAT_MAP_TILE_SHIFT_Y; y < DISPLAY_TILE_HEIGHT; y++)
    {
        for (u32 x = 0; x < DISPLAY_TILE_WIDTH; x++)
        {
            u32 i = FindHabitatMarker(GetRegionMapSecIdAt(x, y - HABITAT_MAP_TILE_SHIFT_Y));

            if (i == sPokedex->habitatMarkerCount)
            {
                continue;
            }

            struct HabitatMarker *marker = &sPokedex->habitatMarkers[i];
            if (marker->cellCount == 0)
            {
                marker->anchorX = x * TILE_WIDTH + TILE_WIDTH / 2;
                marker->anchorY = y * TILE_HEIGHT + TILE_HEIGHT / 2;
            }
            marker->sumX += x;
            marker->sumY += y;
            marker->cellCount++;
        }
    }

    for (u32 y = HABITAT_MAP_TILE_SHIFT_Y; y < DISPLAY_TILE_HEIGHT; y++)
    {
        for (u32 x = 0; x < DISPLAY_TILE_WIDTH; x++)
        {
            u32 i = FindHabitatMarker(GetRegionMapSecIdAt(x, y - HABITAT_MAP_TILE_SHIFT_Y));

            if (i == sPokedex->habitatMarkerCount)
            {
                continue;
            }

            struct HabitatMarker *marker = &sPokedex->habitatMarkers[i];
            if (GetHabitatCentroidDistance(marker, x, y) < GetHabitatCentroidDistance(marker, marker->anchorX / TILE_WIDTH, marker->anchorY / TILE_HEIGHT))
            {
                marker->anchorX = x * TILE_WIDTH + TILE_WIDTH / 2;
                marker->anchorY = y * TILE_HEIGHT + TILE_HEIGHT / 2;
            }
        }
    }
}

static void BuildHabitatGlowTilemap(void)
{
    u16 *tilemap = sPokedex->bg2TilemapBuffer;

    FillBgTilemapBufferRect(2, 0, 0, 0, TILEMAP_TILE_WIDTH, PROMPT_BAR_TILE_Y, 0);

    for (u32 gy = 0; gy < HABITAT_GRID_HEIGHT; gy++)
    {
        for (u32 gx = 0; gx < HABITAT_GRID_WIDTH; gx++)
        {
            u32 x = gx + HABITAT_GRID_TILE_X;
            u32 y = gy + HABITAT_GRID_TILE_Y;
            u32 mapSec = GetRegionMapSecIdAt(x, y);

            if (mapSec < MAPSEC_NONE && (sPokedex->habitatFlags[mapSec] & HABITAT_FLAG_ROUTE))
            {
                tilemap[y * TILEMAP_TILE_WIDTH + x] = HABITAT_GLOW_FULL;
            }
        }
    }

    for (u32 y = 0; y < PROMPT_BAR_TILE_Y; y++)
    {
        for (u32 x = 0; x < TILEMAP_TILE_WIDTH; x++)
        {
            u32 j = y * TILEMAP_TILE_WIDTH + x;

            if (tilemap[j] != HABITAT_GLOW_FULL)
            {
                continue;
            }

            if (x != 0 && tilemap[j - 1] != HABITAT_GLOW_FULL)
            {
                tilemap[j - 1] |= GLOW_EDGE_L;
            }
            if (x != TILEMAP_TILE_WIDTH - 1 && tilemap[j + 1] != HABITAT_GLOW_FULL)
            {
                tilemap[j + 1] |= GLOW_EDGE_R;
            }
            if (y != 0 && tilemap[j - TILEMAP_TILE_WIDTH] != HABITAT_GLOW_FULL)
            {
                tilemap[j - TILEMAP_TILE_WIDTH] |= GLOW_EDGE_T;
            }
            if (y != PROMPT_BAR_TILE_Y - 1 && tilemap[j + TILEMAP_TILE_WIDTH] != HABITAT_GLOW_FULL)
            {
                tilemap[j + TILEMAP_TILE_WIDTH] |= GLOW_EDGE_B;
            }

            if (x != 0 && y != 0 && tilemap[j - TILEMAP_TILE_WIDTH - 1] != HABITAT_GLOW_FULL)
            {
                tilemap[j - TILEMAP_TILE_WIDTH - 1] |= GLOW_CORNER_TL;
            }
            if (x != TILEMAP_TILE_WIDTH - 1 && y != 0 && tilemap[j - TILEMAP_TILE_WIDTH + 1] != HABITAT_GLOW_FULL)
            {
                tilemap[j - TILEMAP_TILE_WIDTH + 1] |= GLOW_CORNER_TR;
            }
            if (x != 0 && y != PROMPT_BAR_TILE_Y - 1 && tilemap[j + TILEMAP_TILE_WIDTH - 1] != HABITAT_GLOW_FULL)
            {
                tilemap[j + TILEMAP_TILE_WIDTH - 1] |= GLOW_CORNER_BL;
            }
            if (x != TILEMAP_TILE_WIDTH - 1 && y != PROMPT_BAR_TILE_Y - 1 && tilemap[j + TILEMAP_TILE_WIDTH + 1] != HABITAT_GLOW_FULL)
            {
                tilemap[j + TILEMAP_TILE_WIDTH + 1] |= GLOW_CORNER_BR;
            }
        }
    }

    for (u32 i = 0; i < PROMPT_BAR_TILE_Y * TILEMAP_TILE_WIDTH; i++)
    {
        if (tilemap[i] == HABITAT_GLOW_FULL)
        {
            tilemap[i] = (HABITAT_GLOW_PAL_NUM << 12) | (HABITAT_GLOW_BASE_TILE + GLOW_TILE_FULL);
        }
        else if (tilemap[i] != 0)
        {
            tilemap[i] = (HABITAT_GLOW_PAL_NUM << 12) | (HABITAT_GLOW_BASE_TILE + sAreaGlowTilemapMapping[tilemap[i]]);
        }
    }
    ScheduleBgCopyTilemapToVram(2);
}

static void ShowHabitatGlow(void)
{
    if (sPokedex->habitatView == HABITAT_VIEW_ROUTES)
    {
        BuildHabitatGlowTilemap();
    }
    sPokedex->habitatGlowFrame = 0;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, BLEND_MAX));
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN1_ON);
    sPokedex->habitatGlowShown = TRUE;
}

static void UpdateHabitatGlow(void)
{
    sPokedex->habitatGlowFrame = (sPokedex->habitatGlowFrame + 1) % HABITAT_GLOW_CYCLE_FRAMES;

    u32 lo = sPokedex->habitatGlowFrame * (HABITAT_GLOW_PULSE_MASK + 1) / HABITAT_GLOW_CYCLE_FRAMES;
    u32 hi = (lo + HABITAT_GLOW_HI_OFFSET) & HABITAT_GLOW_PULSE_MASK;

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gSineTable[lo] >> HABITAT_GLOW_SINE_SHIFT, gSineTable[hi] >> HABITAT_GLOW_SINE_SHIFT));
}

static void HideHabitatGlow(void)
{
    if (!sPokedex->habitatGlowShown)
    {
        return;
    }

    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, BLEND_MAX));
    FillBgTilemapBufferRect(2, 0, 0, 0, TILEMAP_TILE_WIDTH, PROMPT_BAR_TILE_Y, 0);
    ScheduleBgCopyTilemapToVram(2);
    sPokedex->habitatGlowShown = FALSE;
}

static void CreateHabitatMarkers(void)
{
    u32 kind = (sPokedex->habitatView == HABITAT_VIEW_ROUTES) ? HABITAT_FLAG_ROUTE : HABITAT_FLAG_LANDMARK;

    sPokedex->habitatMarkerCount = 0;
    for (u32 mapSec = 0; mapSec < MAPSEC_NONE && sPokedex->habitatMarkerCount < MAX_SPRITES; mapSec++)
    {
        if (sPokedex->habitatFlags[mapSec] & kind)
        {
            struct HabitatMarker *marker = &sPokedex->habitatMarkers[sPokedex->habitatMarkerCount++];

            memset(marker, 0, sizeof(*marker));
            marker->mapSec = mapSec;
        }
    }

    if (SWSH_DEX_HABITAT_GLOWS && sPokedex->habitatView == HABITAT_VIEW_ROUTES)
    {
        for (u32 i = 0; i < sPokedex->habitatMarkerCount; i++)
        {
            sPokedex->habitatMarkers[i].spriteId = SPRITE_NONE;
        }
        ShowHabitatGlow();
        return;
    }

    SetHabitatMarkerAnchors();

    for (u32 i = 0; i < sPokedex->habitatMarkerCount; i++)
    {
        struct HabitatMarker *marker = &sPokedex->habitatMarkers[i];

        marker->spriteId = CreateSprite(SWSH_DEX_HABITAT_GLOWS ? &sSpriteTemplate_HabitatDot : &sSpriteTemplate_HabitatMarker,
                                        marker->anchorX, marker->anchorY - HABITAT_MARKER_SIZE / 2, SUBPRIORITY_HABITAT_MARKER);
        if (marker->spriteId == MAX_SPRITES)
        {
            sPokedex->habitatMarkerCount = i;
            break;
        }
    }

    if (SWSH_DEX_HABITAT_GLOWS)
    {
        ShowHabitatGlow();
    }
}

static void DestroyHabitatMarkers(void)
{
    HideHabitatGlow();
    for (u32 i = 0; i < sPokedex->habitatMarkerCount; i++)
    {
        if (sPokedex->habitatMarkers[i].spriteId != SPRITE_NONE)
        {
            DestroySprite(&gSprites[sPokedex->habitatMarkers[i].spriteId]);
        }
    }
    sPokedex->habitatMarkerCount = 0;
}

static s32 GetHabitatCursorX(void)
{
    return HABITAT_CELL_CENTER_X(sPokedex->habitatCursorX) - sPokedex->habitatCursorDeltaX * sPokedex->habitatCursorMoveFrames * TILE_WIDTH / sPokedex->habitatCursorStepFrames;
}

static s32 GetHabitatCursorY(void)
{
    return HABITAT_CELL_CENTER_Y(sPokedex->habitatCursorY) - sPokedex->habitatCursorDeltaY * sPokedex->habitatCursorMoveFrames * TILE_HEIGHT / sPokedex->habitatCursorStepFrames;
}

static u32 GetHabitatCursorBob(void)
{
    u32 step = sPokedex->habitatCursorBobTimer / HABITAT_CURSOR_BOB_FRAMES;

    return (step <= HABITAT_CURSOR_BOB_RANGE) ? step : HABITAT_CURSOR_BOB_RANGE * 2 - step;
}

static void SpriteCB_HabitatCursor(struct Sprite *sprite)
{
    sprite->x = GetHabitatCursorX() + HABITAT_CURSOR_OFFSET_X;
    sprite->y = GetHabitatCursorY() + HABITAT_CURSOR_OFFSET_Y - GetHabitatCursorBob();
}

static void HandleHabitatCursorInput(void)
{
    s32 dx = 0;
    s32 dy = 0;

    if (!JOY_HELD(DPAD_ANY))
    {
        sPokedex->habitatCursorStepped = FALSE;
        return;
    }
    if (sPokedex->habitatCursorMoveFrames != 0)
    {
        return;
    }

    if (JOY_HELD(DPAD_UP) && sPokedex->habitatCursorY > 0)
    {
        dy = -1;
    }
    if (JOY_HELD(DPAD_DOWN) && sPokedex->habitatCursorY < HABITAT_GRID_HEIGHT - 1)
    {
        dy = 1;
    }
    if (JOY_HELD(DPAD_LEFT) && sPokedex->habitatCursorX > 0)
    {
        dx = -1;
    }
    if (JOY_HELD(DPAD_RIGHT) && sPokedex->habitatCursorX < HABITAT_GRID_WIDTH - 1)
    {
        dx = 1;
    }
    if (dx != 0 || dy != 0)
    {
        sPokedex->habitatCursorX += dx;
        sPokedex->habitatCursorY += dy;
        sPokedex->habitatCursorDeltaX = dx;
        sPokedex->habitatCursorDeltaY = dy;
        sPokedex->habitatCursorStepFrames = sPokedex->habitatCursorStepped ? HABITAT_CURSOR_MOVE_FRAMES : HABITAT_CURSOR_FIRST_STEP_FRAMES;
        sPokedex->habitatCursorMoveFrames = sPokedex->habitatCursorStepFrames;
        sPokedex->habitatCursorStepped = TRUE;
    }
}

static void CreateHabitatCursor(void)
{
    struct RegionMap *regionMap = Alloc(sizeof(*regionMap));

    ShowRegionMapForPokedexAreaScreen(regionMap);
    sPokedex->habitatCursorX = regionMap->playerIconSpritePosX - HABITAT_GRID_TILE_X;
    sPokedex->habitatCursorY = regionMap->playerIconSpritePosY - HABITAT_GRID_TILE_Y;
    Free(regionMap);
    sPokedex->habitatCursorMoveFrames = 0;
    sPokedex->habitatCursorBobTimer = 0;
    sPokedex->habitatCursorStepFrames = HABITAT_CURSOR_MOVE_FRAMES;
    sPokedex->habitatCursorStepped = FALSE;
    sPokedex->habitatCursorSpriteId = CreateSprite(&sSpriteTemplate_HabitatCursor, 0, 0, SUBPRIORITY_CURSOR);
    sPokedex->habitatCursorShown = TRUE;
}

static void DestroyHabitatCursor(void)
{
    if (sPokedex->habitatCursorShown)
    {
        DestroySprite(&gSprites[sPokedex->habitatCursorSpriteId]);
        sPokedex->habitatCursorShown = FALSE;
    }
    sPokedex->hoverMapSec = MAPSEC_NONE;
}

static u32 GetHabitatHoverMapSec(void)
{
    if (SWSH_DEX_HABITAT_GLOWS && sPokedex->habitatView == HABITAT_VIEW_ROUTES)
    {
        u32 mapSec = GetRegionMapSecIdAt(GetHabitatCursorX() / TILE_WIDTH, GetHabitatCursorY() / TILE_HEIGHT);

        if (mapSec >= MAPSEC_NONE)
        {
            return MAPSEC_NONE;
        }
        if (sPokedex->habitatFlags[mapSec] & HABITAT_FLAG_ROUTE)
        {
            return mapSec;
        }
        if (HABITAT_POPUP_PERSISTENT && !IsHabitatLandmarkOverride(mapSec))
        {
            return mapSec;
        }
        return MAPSEC_NONE;
    }

    u32 tileX = GetHabitatCursorX() / TILE_WIDTH;
    u32 tileY = GetHabitatCursorY() / TILE_HEIGHT;

    for (u32 i = 0; i < sPokedex->habitatMarkerCount; i++)
    {
        const struct HabitatMarker *marker = &sPokedex->habitatMarkers[i];

        if (marker->anchorX / TILE_WIDTH == tileX && (marker->anchorY - HABITAT_MARKER_SIZE / 2) / TILE_HEIGHT == tileY)
        {
            return marker->mapSec;
        }
    }
    return MAPSEC_NONE;
}

static bool32 IsHabitatPopupCovering(u32 mapSec, bool32 right)
{
    s32 boxX;
    s32 boxY;
    s32 fpLeft = right ? HABITAT_POPUP_RIGHT_X : 0;
    s32 fpRight = right ? DISPLAY_WIDTH : WIN_HABITAT_POPUP_WIDTH * TILE_WIDTH;

    if (SWSH_DEX_HABITAT_GLOWS || mapSec == MAPSEC_NONE)
    {
        boxX = GetHabitatCursorX() + HABITAT_CURSOR_OFFSET_X - HABITAT_CURSOR_SIZE / 2;
        boxY = GetHabitatCursorY() + HABITAT_CURSOR_OFFSET_Y - HABITAT_CURSOR_BOB_RANGE - HABITAT_CURSOR_SIZE / 2;
        return boxX < fpRight && boxX + HABITAT_CURSOR_SIZE > fpLeft && boxY < HABITAT_POPUP_HIDDEN_Y;
    }
    else
    {
        const struct HabitatMarker *marker = &sPokedex->habitatMarkers[FindHabitatMarker(mapSec)];

        boxX = marker->anchorX - HABITAT_MARKER_SIZE / 2;
        boxY = marker->anchorY - HABITAT_MARKER_SIZE;
        return boxX < fpRight && boxX + HABITAT_MARKER_SIZE > fpLeft && boxY < HABITAT_POPUP_HIDDEN_Y;
    }
}

static void DrawHabitatPopup(u32 mapSec)
{
    u32 flags = 0;
    u32 times = 0;

    if (mapSec != MAPSEC_NONE)
    {
        flags = sPokedex->habitatFlags[mapSec];
        times = sPokedex->habitatTimes[mapSec];
    }
    CopyToWindowPixelBuffer(WIN_HABITAT_POPUP, sEncounterPopup_Gfx, 0, 0);
    if (sPokedex->habitatMode == HABITAT_MODE_TIMES)
    {
        for (u32 t = 0; t < TIMES_OF_DAY_COUNT; t++)
        {
            bool32 active = (times & (1 << t)) != 0;

            BlitBitmapRectToWindow(WIN_HABITAT_POPUP, sEncounterTimes_Gfx, t * HABITAT_ICON_SIZE, active ? 0 : HABITAT_ICON_SIZE, HABITAT_TIME_ICONS_WIDTH, HABITAT_ICON_SIZE * 2,
                                   HABITAT_ICON_X(t, TIMES_OF_DAY_COUNT), HABITAT_ICON_Y, HABITAT_ICON_SIZE, HABITAT_ICON_SIZE);
        }
    }
    else
    {
        u32 count = HABITAT_ENCOUNTER_TYPE_COUNT;

        if (SWSH_DEX_ENCOUNTER_TYPE_ACTIVE_ONLY)
        {
            count = 0;
            for (u32 i = 0; i < HABITAT_ENCOUNTER_TYPE_COUNT; i++)
            {
                if (flags & (1 << i))
                {
                    count++;
                }
            }
        }

        for (u32 i = 0, slot = 0; i < HABITAT_ENCOUNTER_TYPE_COUNT; i++)
        {
            bool32 active = (flags & (1 << i)) != 0;

            if (SWSH_DEX_ENCOUNTER_TYPE_ACTIVE_ONLY && !active)
            {
                continue;
            }
            BlitBitmapRectToWindow(WIN_HABITAT_POPUP, sEncounterTypes_Gfx, i * HABITAT_ICON_SIZE, active ? 0 : HABITAT_ICON_SIZE, HABITAT_ENCOUNTER_TYPE_ICONS_WIDTH, HABITAT_ICON_SIZE * 2,
                                   HABITAT_ICON_X(slot, count), HABITAT_ICON_Y, HABITAT_ICON_SIZE, HABITAT_ICON_SIZE);
            slot++;
        }
    }
    if (mapSec != MAPSEC_NONE)
    {
        GetMapName(gStringVar1, mapSec, 0);
        PrintDexText(WIN_HABITAT_POPUP, FONT_SHORT_NARROW,
                     HABITAT_POPUP_NAME_X + GetStringCenterAlignXOffset(FONT_SHORT_NARROW, gStringVar1, HABITAT_POPUP_NAME_WIDTH),
                     HABITAT_POPUP_NAME_Y,
                     COLORID_HABITAT_LOCATION, gStringVar1);
    }
    CopyWindowToVram(WIN_HABITAT_POPUP, COPYWIN_GFX);
    sPokedex->popupMapSec = mapSec;
    sPokedex->popupStale = FALSE;
    sPokedex->popupShown = TRUE;
}

static void PrintHabitatPopup(u32 mapSec)
{
    sPokedex->popupRight = !IsHabitatPopupCovering(mapSec, TRUE);
    ChangeBgX(1, sPokedex->popupRight ? -(HABITAT_POPUP_RIGHT_X << 8) : 0, BG_COORD_SET);
    ChangeBgY(1, HABITAT_POPUP_HIDDEN_Y << 8, BG_COORD_SET);
    DrawHabitatPopup(mapSec);
    sPokedex->popupSlidePending = TRUE;
}

static void SlideHabitatPopup(s32 y)
{
    struct ComfyAnim *anim = &gComfyAnims[sPokedex->popupAnimId];

    InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = anim->position,
        .to = Q_24_8(y),
        .durationFrames = HABITAT_POPUP_SLIDE_FRAMES,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    }, anim);
}

static void ResetHabitatPopup(void)
{
    InitComfyAnim_Easing(&(struct ComfyAnimEasingConfig){
        .from = Q_24_8(HABITAT_POPUP_HIDDEN_Y),
        .to = Q_24_8(HABITAT_POPUP_HIDDEN_Y),
        .durationFrames = 1,
        .easingFunc = ComfyAnimEasing_EaseOutCubic,
    }, &gComfyAnims[sPokedex->popupAnimId]);
    sPokedex->popupShown = FALSE;
    sPokedex->popupSlidePending = FALSE;
    sPokedex->popupRight = FALSE;
}

static bool32 UpdateHabitatPopup(void)
{
    struct ComfyAnim *anim = &gComfyAnims[sPokedex->popupAnimId];
    bool32 slidingOut = (anim->config.data.easing.to == Q_24_8(HABITAT_POPUP_HIDDEN_Y));
    bool32 drawn = FALSE;

    if (sPokedex->popupSlidePending)
    {
        sPokedex->popupSlidePending = FALSE;
        SlideHabitatPopup(0);
    }
    else if (!HABITAT_POPUP_PERSISTENT && sPokedex->hoverMapSec == MAPSEC_NONE)
    {
        if (!slidingOut)
        {
            SlideHabitatPopup(HABITAT_POPUP_HIDDEN_Y);
        }
        else if (anim->completed)
        {
            sPokedex->popupShown = FALSE;
        }
    }
    else if (!sPokedex->popupShown || (slidingOut && anim->completed))
    {
        PrintHabitatPopup(sPokedex->hoverMapSec);
        return TRUE;
    }
    else if (IsHabitatPopupCovering(sPokedex->hoverMapSec, sPokedex->popupRight))
    {
        if (!slidingOut)
        {
            SlideHabitatPopup(HABITAT_POPUP_HIDDEN_Y);
        }
    }
    else
    {
        if (sPokedex->popupMapSec != sPokedex->hoverMapSec || sPokedex->popupStale)
        {
            DrawHabitatPopup(sPokedex->hoverMapSec);
            drawn = TRUE;
        }
        if (slidingOut)
        {
            SlideHabitatPopup(0);
        }
    }
    ChangeBgY(1, ReadComfyAnimValueSmooth(anim) << 8, BG_COORD_SET);
    return drawn;
}

static void UpdateHabitat(bool32 frameFree)
{
    switch (sPokedex->habitatStep)
    {
    case HABITAT_STEP_WAIT_PAGE:
        if (sPokedex->bg1Page == DEX_PAGE_HABITAT && sPokedex->bg1Alpha == BLEND_MAX)
        {
            sPokedex->habitatStep++;
        }
        break;
    case HABITAT_STEP_MARKERS:
        CreateHabitatMarkers();
        sPokedex->habitatStep++;
        frameFree = FALSE;
        break;
    case HABITAT_STEP_CURSOR:
        if (sPokedex->habitatMarkerCount != 0 && !sPokedex->habitatCursorShown)
        {
            CreateHabitatCursor();
        }
        sPokedex->habitatStep++;
        break;
    }

    if (sPokedex->habitatCursorShown)
    {
        sPokedex->habitatCursorBobTimer = (sPokedex->habitatCursorBobTimer + 1) % (HABITAT_CURSOR_BOB_FRAMES * HABITAT_CURSOR_BOB_RANGE * 2);
        if (sPokedex->habitatCursorMoveFrames != 0)
        {
            sPokedex->habitatCursorMoveFrames--;
        }
        if (sPokedex->habitatStep == HABITAT_STEP_READY)
        {
            sPokedex->hoverMapSec = GetHabitatHoverMapSec();
            if (UpdateHabitatPopup())
            {
                frameFree = FALSE;
            }
        }
    }

    if (frameFree && sPokedex->promptStale)
    {
        sPokedex->promptStale = FALSE;
        PrintPrompt();
    }
}

static void PrintPrompt(void)
{
    const u8 *str = NULL;

    FillWindowPixelBuffer(WIN_PROMPT, PIXEL_FILL(0));
    if (sPokedex->page == DEX_PAGE_LIST)
    {
        if (SWSH_DEX_HABITAT_ACCESS_FROM_LIST)
        {
            str = COMPOUND_STRING("{A_BUTTON} Details{CLEAR 6}{SELECT_BUTTON} Sort{CLEAR 6}{START_BUTTON} Habitat{CLEAR 6}{R_BUTTON} Evaluate");
        }
        else
        {
            str = COMPOUND_STRING("{A_BUTTON} Details{CLEAR 6}{SELECT_BUTTON} Sort{CLEAR 6}{R_BUTTON} Evaluate{CLEAR 7}{B_BUTTON} Back");
        }
    }
    else if (sPokedex->page == DEX_PAGE_ENTRY)
    {
        sPokedex->promptHasForms = (GetDexFormCount() > 1);
        if (sPokedex->promptHasForms)
        {
            str = COMPOUND_STRING("{A_BUTTON} Motion/Cry{CLEAR 6}{START_BUTTON} Habitat{CLEAR 7}{DPAD_LEFTRIGHT} Forms{CLEAR 7}{B_BUTTON} Back");
        }
        else
        {
            str = COMPOUND_STRING("{A_BUTTON} Motion/Cry{CLEAR 6}{START_BUTTON} Habitat{CLEAR 7}{B_BUTTON} Back");
        }
    }
    else if (sPokedex->page == DEX_PAGE_HABITAT)
    {
        u8 *end = gStringVar4;

        if (SWSH_DEX_ENCOUNTER_TIME && HabitatViewHasLocations(sPokedex->habitatView))
        {
            if (sPokedex->habitatMode == HABITAT_MODE_TYPES)
            {
                end = StringCopy(end, COMPOUND_STRING("{L_BUTTON} Times{CLEAR 7}"));
            }
            else
            {
                end = StringCopy(end, COMPOUND_STRING("{L_BUTTON} Encounters{CLEAR 7}"));
            }
        }
        if (sPokedex->habitatView == HABITAT_VIEW_ROUTES && HabitatViewHasLocations(HABITAT_VIEW_LANDMARKS))
        {
            end = StringCopy(end, COMPOUND_STRING("{R_BUTTON} Landmarks{CLEAR 7}"));
        }
        else if (sPokedex->habitatView == HABITAT_VIEW_LANDMARKS && HabitatViewHasLocations(HABITAT_VIEW_ROUTES))
        {
            end = StringCopy(end, COMPOUND_STRING("{R_BUTTON} Routes{CLEAR 7}"));
        }
        StringCopy(end, COMPOUND_STRING("{B_BUTTON} Back"));
        str = gStringVar4;
    }

    if (str != NULL)
    {
        PrintDexText(WIN_PROMPT, FONT_SHORT_NARROW, GetStringRightAlignXOffset(FONT_SHORT_NARROW, str, WIN_PROMPT_WIDTH * TILE_WIDTH),
                     PROMPT_TEXT_Y, COLORID_PROMPT, str);
    }

    CopyWindowToVram(WIN_PROMPT, COPYWIN_GFX);
}

static void SetPage(enum DexPage page)
{
    DestroyHabitatMarkers();
    DestroyHabitatCursor();
    ResetHabitatPopup();
    if (sPokedex->entryInPlace && !IsBg1PagePrinted(DEX_PAGE_ENTRY))
    {
        sPokedex->monStale = TRUE;
    }
    sPokedex->entryInPlace = FALSE;
    ClearEntryKeepStatic();
    sPokedex->listStale = FALSE;
    if (page == DEX_PAGE_HABITAT)
    {
        sPokedex->habitatReturnPage = sPokedex->page;
    }
    sPokedex->page = page;
    sPokedex->entryArrowsFade = TRUE;
    sPokedex->bg1PrintStep = 0;
    sPokedex->promptStale = FALSE;
    if (page == DEX_PAGE_HABITAT)
    {
        // delay data and prompt, see Task_SwShPokedexInput
        sPokedex->habitatStep = HABITAT_STEP_BUILD;

        if (sPokedex->bg1Page == DEX_PAGE_HABITAT)
        {
            sPokedex->bg1Stale = TRUE;
        }
    }
    else
    {
        sPokedex->habitatStep = HABITAT_STEP_IDLE;
        PrintPrompt();
    }
}

static bool32 UpdatePageTransition(bool32 frameFree)
{
    enum DexPage page = sPokedex->page;
    bool32 wantHabitat = (page == DEX_PAGE_HABITAT);
    bool32 bg1Printed = IsBg1PagePrinted(page);

    if (frameFree && sPokedex->listStale)
    {
        PrintBg1PageStep(DEX_PAGE_LIST);
        frameFree = FALSE;
        if (IsBg1PagePrinted(DEX_PAGE_LIST))
        {
            CopyWindowToVram(WIN_LIST, COPYWIN_GFX);
            sPokedex->listStale = FALSE;
        }
    }

    if (frameFree && (sPokedex->bg1Page != page || sPokedex->bg1Stale) && !bg1Printed)
    {
        PrintBg1PageStep(page);
        frameFree = FALSE;
        if (sPokedex->entryInPlace && IsBg1PagePrinted(page))
        {
            sPokedex->monStale = TRUE;
        }
    }

    if (sPokedex->bg1Alpha > 0 && (sPokedex->bg1Page != page || (sPokedex->bg1Stale && !sPokedex->entryInPlace)))
    {
        UpdateBg1Fade(FALSE);
    }
    else if (page != DEX_PAGE_LIST && sPokedex->spriteAlpha > 0)
    {
        UpdateSpriteFade(FALSE);
    }
    else if (page == DEX_PAGE_HABITAT && sPokedex->monAlpha > 0)
    {
        UpdateMonFade(FALSE);
    }
    else if (sPokedex->monAlpha > 0 && sPokedex->monAlpha < BLEND_MAX)
    {
        UpdateMonFade(TRUE);
    }
    else if (page != DEX_PAGE_HABITAT && sPokedex->bg2Page == page && sPokedex->bg2Alpha == BLEND_MAX)
    {
        if (sPokedex->monAlpha < BLEND_MAX)
        {
            UpdateMonFade(TRUE);
        }
        else if (page == DEX_PAGE_LIST && sPokedex->spriteAlpha < BLEND_MAX)
        {
            UpdateSpriteFade(TRUE);
        }
        else if (sPokedex->bg1Page != page || sPokedex->bg1Stale)
        {
            if (bg1Printed && frameFree)
            {
                SetBg1PageWindows(page);
                frameFree = FALSE;
            }
        }
        else
        {
            UpdateBg1Fade(TRUE);
        }
    }
    else if (sPokedex->bg3Habitat != wantHabitat || sPokedex->bg3White > 0)
    {
        if (sPokedex->bg2Page != DEX_PAGE_HABITAT || sPokedex->bg2Alpha < BLEND_MAX)
        {
            UpdateBg2Fade(DEX_PAGE_HABITAT);
        }
        else
        {
            UpdateBg3Whiteout(wantHabitat);
        }
    }
    else if (page == DEX_PAGE_HABITAT && (sPokedex->bg1Page != page || sPokedex->bg1Stale))
    {
        if (bg1Printed && frameFree)
        {
            SetBg1PageWindows(page);
            frameFree = FALSE;
        }
    }
    else if (page == DEX_PAGE_HABITAT && sPokedex->bg1Alpha < BLEND_MAX)
    {
        UpdateBg1Fade(TRUE);
    }
    else if (sPokedex->habitatGlowShown)
    {
        UpdateHabitatGlow();
    }
    else
    {
        UpdateBg2Fade(page);
    }
    return frameFree;
}

static void UpdateBg3Slide(void)
{
    s32 targetX = (sPokedex->page == DEX_PAGE_ENTRY && !sPokedex->bg3Habitat) ? BG3_SLIDE_DISTANCE : 0;
    s32 delta = targetX - sPokedex->bg3X;

    if (delta == 0)
        return;

    s32 step = delta / BG3_SLIDE_EASE_DIV;
    if (step == 0)
        step = (delta > 0) ? 1 : -1;

    sPokedex->bg3X += step;
    ChangeBgX(3, sPokedex->bg3X << 8, BG_COORD_SET);
    if (sPokedex->monSpriteId != SPRITE_NONE)
    {
        gSprites[sPokedex->monSpriteId].y = GetMonSpriteY();
    }
}

static void Task_ExitSwShPokedex(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        DestroyMonSprite();
        DestroyMonSpritesGfxManager(MON_SPR_GFX_MANAGER_A);
        DestroyListSprites();
        FreeAllWindowBuffers();
        UnsetBgTilemapBuffer(0);
        UnsetBgTilemapBuffer(1);
        UnsetBgTilemapBuffer(2);
        UnsetBgTilemapBuffer(3);
        sLastNatNum = sPokedex->listNatNum[sPokedex->listCursor];
        TRY_FREE_AND_SET_NULL(sPokedex);
        DestroyTask(taskId);
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
    }
}

static void OpenSortMenu(void)
{
    LoadUserWindowBorderGfx(WIN_SORT_MENU, WIN_SORT_MENU_FRAME_BASE_TILE, BG_PLTT_ID(STD_WINDOW_PALETTE_NUM));
    DrawStdFrameWithCustomTileAndPalette(WIN_SORT_MENU, FALSE, WIN_SORT_MENU_FRAME_BASE_TILE, STD_WINDOW_PALETTE_NUM);
    for (u32 row = 0; row < SORT_ROW_COUNT; row++)
    {
        PrintDexText(WIN_SORT_MENU, FONT_SHORT_NARROW, SORT_MENU_TEXT_X, row * SORT_MENU_ROW_HEIGHT + SORT_MENU_TEXT_Y,
                     COLORID_MENU_TEXT, sSortRows[row].menuText);
    }
    PrintDexText(WIN_SORT_MENU, FONT_SHORT_NARROW, SORT_MENU_TEXT_X, SORT_MENU_ROW_BACK * SORT_MENU_ROW_HEIGHT + SORT_MENU_TEXT_Y,
                 COLORID_MENU_TEXT, COMPOUND_STRING("Back"));
    CopyWindowToVram(WIN_SORT_MENU, COPYWIN_FULL);

    sPokedex->sortMenuOpen = TRUE;
    sPokedex->sortMenuRow = GetActiveSortRow();
    SnapCursorTo(SORT_MENU_ROW_CENTER_Y(sPokedex->sortMenuRow));
}

static void CloseSortMenu(void)
{
    ClearStdWindowAndFrameToTransparent(WIN_SORT_MENU, TRUE);
    sPokedex->sortMenuOpen = FALSE;
    SnapCursorTo(LIST_ROW_CENTER_Y(sPokedex->listCursor - sPokedex->listScroll));
}

static void MoveSortMenuCursor(s32 delta, bool32 allowWrap)
{
    u32 lastRow = SORT_MENU_ROW_COUNT - 1;
    s32 target = (s32)sPokedex->sortMenuRow + delta;
    u32 row;

    if (target < 0)
    {
        row = (allowWrap && sPokedex->sortMenuRow == 0) ? lastRow : 0;
    }
    else if (target > (s32)lastRow)
    {
        row = (allowWrap && sPokedex->sortMenuRow == lastRow) ? 0 : lastRow;
    }
    else
    {
        row = target;
    }

    if (row == sPokedex->sortMenuRow)
    {
        return;
    }

    sPokedex->sortMenuRow = row;
    SlideCursorTo(SORT_MENU_ROW_CENTER_Y(row), GetSlideDuration());
}

static void ApplySortRow(u32 row)
{
    u32 oldNatNum = sPokedex->listNatNum[sPokedex->listCursor];

    gSaveBlock2Ptr->pokedex.order = sSortRows[row].order;
    BuildDexList();
    SeekListTo(GetListIndex(oldNatNum));
    sPokedex->listStale = TRUE;
    PrintTopBar();
    SlideScrollThumb(SLIDE_FRAMES);
    if (sPokedex->listNatNum[sPokedex->listCursor] != oldNatNum)
    {
        sPokedex->monStale = TRUE;
        sPokedex->monAnimPending = TRUE;
    }
}

static void HandleSortMenuInput(void)
{
    if (JOY_NEW(A_BUTTON))
    {
        if (sPokedex->sortMenuRow != SORT_MENU_ROW_BACK && sPokedex->sortMenuRow != GetActiveSortRow())
        {
            ApplySortRow(sPokedex->sortMenuRow);
        }
        CloseSortMenu();
    }
    else if (JOY_NEW(B_BUTTON))
    {
        CloseSortMenu();
    }
    else if (JOY_REPEAT(DPAD_UP))
    {
        MoveSortMenuCursor(-1, JOY_NEW(DPAD_UP));
    }
    else if (JOY_REPEAT(DPAD_DOWN))
    {
        MoveSortMenuCursor(1, JOY_NEW(DPAD_DOWN));
    }
}

static void Task_SwShPokedexInput(u8 taskId)
{
    bool32 frameFree = TRUE;

    if (sPokedex->monStale)
    {
        UpdateMonSprite();
        frameFree = FALSE;
    }
    else if (sPokedex->habitatStep == HABITAT_STEP_BUILD)
    {
        BuildHabitatData(NationalPokedexNumToSpecies(sPokedex->listNatNum[sPokedex->listCursor]));
        sPokedex->habitatView = HabitatViewHasLocations(HABITAT_VIEW_ROUTES) ? HABITAT_VIEW_ROUTES : HABITAT_VIEW_LANDMARKS;
        sPokedex->habitatStep = HABITAT_STEP_WAIT_PAGE;
        sPokedex->promptStale = TRUE;
        frameFree = FALSE;
    }
    UpdateBg3Slide();
    frameFree = UpdatePageTransition(frameFree);
    if (sPokedex->page == DEX_PAGE_ENTRY && sPokedex->bg1Page == DEX_PAGE_ENTRY && sPokedex->bg1Alpha == BLEND_MAX)
    {
        sPokedex->entryArrowsFade = FALSE;
    }
    UpdateHabitat(frameFree);
    if (SWSH_DEX_MON_IDLE_ANIMS)
    {
        RunMonIdleTimer();
    }

    if (gPaletteFade.active)
        return;

    switch (sPokedex->page)
    {
    case DEX_PAGE_LIST:
        if (sPokedex->sortMenuOpen)
        {
            HandleSortMenuInput();
            break;
        }
        if (JOY_NEW(A_BUTTON))
        {
            if (IsListIndexSeen(sPokedex->listCursor))
            {
                SetPage(DEX_PAGE_ENTRY);
            }
        }
        else if (JOY_NEW(B_BUTTON))
        {
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            gTasks[taskId].func = Task_ExitSwShPokedex;
        }
        else if (SWSH_DEX_HABITAT_ACCESS_FROM_LIST && JOY_NEW(START_BUTTON))
        {
            if (IsListIndexSeen(sPokedex->listCursor))
            {
                SetPage(DEX_PAGE_HABITAT);
            }
        }
        else if (JOY_NEW(SELECT_BUTTON) && sPokedex->bg1Page == DEX_PAGE_LIST && sPokedex->bg1Alpha == BLEND_MAX)
        {
            OpenSortMenu();
        }
        else if (JOY_REPEAT(DPAD_UP))
        {
            MoveListCursor(-1, JOY_NEW(DPAD_UP));
        }
        else if (JOY_REPEAT(DPAD_DOWN))
        {
            MoveListCursor(1, JOY_NEW(DPAD_DOWN));
        }
        else if (JOY_REPEAT(DPAD_LEFT))
        {
            MoveListCursor(-LIST_ROWS_SHOWN, FALSE);
        }
        else if (JOY_REPEAT(DPAD_RIGHT))
        {
            MoveListCursor(LIST_ROWS_SHOWN, FALSE);
        }
        break;
    case DEX_PAGE_ENTRY:
        if (JOY_NEW(B_BUTTON))
            SetPage(DEX_PAGE_LIST);
        else if (JOY_NEW(START_BUTTON))
            SetPage(DEX_PAGE_HABITAT);
        else if (JOY_REPEAT(DPAD_UP) && sPokedex->bg1Page == DEX_PAGE_ENTRY)
            MoveEntryCursor(-1, !JOY_NEW(DPAD_UP));
        else if (JOY_REPEAT(DPAD_DOWN) && sPokedex->bg1Page == DEX_PAGE_ENTRY)
            MoveEntryCursor(1, !JOY_NEW(DPAD_DOWN));
        else if (JOY_REPEAT(DPAD_LEFT) && sPokedex->bg1Page == DEX_PAGE_ENTRY)
        {
            MoveEntryForm(-1, !JOY_NEW(DPAD_LEFT));
        }
        else if (JOY_REPEAT(DPAD_RIGHT) && sPokedex->bg1Page == DEX_PAGE_ENTRY)
        {
            MoveEntryForm(1, !JOY_NEW(DPAD_RIGHT));
        }
        else if (JOY_NEW(A_BUTTON))
        {
            sPokedex->monAnimPending = TRUE;
            if (!sPokedex->entryInPlace || IsBg1PagePrinted(DEX_PAGE_ENTRY))
            {
                UpdateMonSprite();
            }
        }
        break;
    case DEX_PAGE_HABITAT:
        if (JOY_NEW(B_BUTTON))
        {
            SetPage(sPokedex->habitatReturnPage);
        }
        else if (JOY_NEW(R_BUTTON) && sPokedex->habitatStep == HABITAT_STEP_READY)
        {
            enum HabitatView other = (sPokedex->habitatView == HABITAT_VIEW_ROUTES) ? HABITAT_VIEW_LANDMARKS : HABITAT_VIEW_ROUTES;

            if (HabitatViewHasLocations(other))
            {
                sPokedex->habitatView = other;
                DestroyHabitatMarkers();
                sPokedex->promptStale = TRUE;
                sPokedex->habitatStep = HABITAT_STEP_MARKERS;
            }
        }
        else if (SWSH_DEX_ENCOUNTER_TIME
              && JOY_NEW(L_BUTTON)
              && sPokedex->habitatStep == HABITAT_STEP_READY
              && sPokedex->habitatCursorShown)
        {
            sPokedex->habitatMode = (sPokedex->habitatMode == HABITAT_MODE_TYPES) ? HABITAT_MODE_TIMES : HABITAT_MODE_TYPES;
            sPokedex->popupStale = TRUE;
            sPokedex->promptStale = TRUE;
        }
        else if (sPokedex->habitatCursorShown)
        {
            HandleHabitatCursorInput();
        }
        break;
    }
}

void CB2_OpenPokedex_SwSh(void)
{
    switch (gMain.state)
    {
    case 0:
    default:
        SetVBlankCallback(NULL);
        ResetVramOamAndBgCntRegs();
        gMain.state++;
        break;
    case 1:
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        ResetPaletteFade();
        FreeAllSpritePalettes();
        gMain.state++;
        break;
    case 2:
        sPokedex = AllocZeroed(sizeof(*sPokedex));
        sPokedex->monSpriteId = SPRITE_NONE;
        CreateMonSpritesGfxManager(MON_SPR_GFX_MANAGER_A, MON_SPR_GFX_MODE_NORMAL);
        sPokedex->cursorAnimId = INVALID_COMFY_ANIM;
        sPokedex->cursorBobAnimId = INVALID_COMFY_ANIM;
        sPokedex->scrollThumbAnimId = INVALID_COMFY_ANIM;
        sPokedex->popupAnimId = INVALID_COMFY_ANIM;
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
        SetBgTilemapBuffer(0, sPokedex->bg0TilemapBuffer);
        SetBgTilemapBuffer(1, sPokedex->bg1TilemapBuffer);
        SetBgTilemapBuffer(2, sPokedex->bg2TilemapBuffer);
        SetBgTilemapBuffer(3, sPokedex->bg3TilemapBuffer);
        InitWindows(sWindowTemplates);
        ResetAllBgsCoordinates();
        ResetTempTileDataBuffers();
        DecompressAndCopyTileDataToVram(3, sSwShPokedex_Gfx, 0, 0, 0);
        if (SWSH_DEX_HABITAT_GLOWS)
        {
            DecompressAndCopyTileDataToVram(2, sHabitatGlow_Gfx, 0, HABITAT_GLOW_BASE_TILE, 0);
        }
        LoadHabitatMapGfx();
        gMain.state++;
        break;
    case 3:
        if (FreeTempTileDataBuffersIfPossible() != TRUE)
        {
            DecompressDataWithHeaderWram(sSwShPokedex_BG3a_Tilemap, sPokedex->bg3TilemapBuffer[0]);
            DecompressDataWithHeaderWram(sSwShPokedex_BG3b_Tilemap, sPokedex->bg3TilemapBuffer[1]);
            CopyBgTilemapBufferToVram(3);
            LoadBg2Page(DEX_PAGE_LIST);
            sPokedex->bg2Alpha = BLEND_MAX;
            sPokedex->bg1Alpha = BLEND_MAX;
            sPokedex->spriteAlpha = BLEND_MAX;
            sPokedex->monAlpha = BLEND_MAX;
            BuildDexList();
            SeekListTo(GetListIndex(sLastNatNum));
            PrintAll();
            CopyWindowToVram(WIN_LIST, COPYWIN_GFX);
            PrintTopBar();
            for (u32 i = sPageWindows[DEX_PAGE_LIST].first; i < sPageWindows[DEX_PAGE_LIST].end; i++)
            {
                PutWindowTilemap(i);
            }
            PutWindowTilemap(WIN_PROMPT);
            PrintPrompt();
            ScheduleBgCopyTilemapToVram(0);
            ScheduleBgCopyTilemapToVram(1);
            gMain.state++;
        }
        break;
    case 4:
        LoadListSpriteGfx();
        CreateListSprites();
        CreateTypeIconSprites();
        CreateArrowSprites();
        sPokedex->monAnimPending = TRUE;
        UpdateMonSprite();
        gMain.state++;
        break;
    case 5:
        LoadPalette(sSwShPokedex_Pal, BG_PLTT_ID(0), DEX_PAL_BANK_COUNT * PLTT_SIZE_4BPP);
        if (SWSH_DEX_HABITAT_GLOWS)
        {
            LoadPalette(sHabitatGlow_Pal, BG_PLTT_ID(HABITAT_GLOW_PAL_NUM), PLTT_SIZE_4BPP);
        }
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_OBJ | BLDCNT_TGT2_BD);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(BLEND_MAX, 0));
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(0, MON_SHIELD_RIGHT));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(0, DISPLAY_HEIGHT));
        SetGpuReg(REG_OFFSET_WIN1H, WIN_RANGE(0, DISPLAY_WIDTH));
        SetGpuReg(REG_OFFSET_WIN1V, WIN_RANGE(PROMPT_BAR_TILE_Y * TILE_HEIGHT, DISPLAY_HEIGHT));
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_ALL);
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        SetVBlankCallback(VBlankCB_SwShPokedex);
        CreateTask(Task_SwShPokedexInput, 0);
        SetMainCallback2(CB2_SwShPokedex);
        break;
    }
}
