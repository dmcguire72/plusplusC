typedef struct PaletteRGB
{
    u8 r, g, b;
} PaletteRGB;

enum
{
    PAL_PLAYER_EDGE,
    PAL_PLAYER_CORE,
    PAL_GEM,
    PAL_GOLD_BAR,
    PAL_WHITE,
    PAL_FIREBALL,
    PAL_FIREBALL_HIGHLIGHT,
    PAL_CELL_BORDER,
    PAL_CELL_BACKGROUND,
    PAL_TEXT,
    PAL_GOLD,
    PAL_DIM,
    PAL_DARK,
    PAL_INPUT_OFF,
    PAL_DAMAGE,
    PAL_RULE,
    PAL_GAME_OVER,
    PAL_BACKGROUND_TOP,
    PAL_BACKGROUND_BOTTOM,
    PAL_COUNT
};

static const PaletteRGB PALETTE[PAL_COUNT] =
{
    [PAL_PLAYER_EDGE]       = {   0, 220, 255 },
    [PAL_PLAYER_CORE]       = { 180, 250, 255 },
    [PAL_GEM]               = { 255, 170,   0 },
    [PAL_GOLD_BAR]           = { 255, 195,   0 },
    [PAL_WHITE]             = { 255, 245, 210 },
    [PAL_FIREBALL]          = { 255,  55,  25 },
    [PAL_FIREBALL_HIGHLIGHT]= { 255, 220,  65 },
    [PAL_CELL_BORDER]       = {  55,  85, 190 },
    [PAL_CELL_BACKGROUND]   = {  12,  14,  38 },
    [PAL_TEXT]              = { 220, 235, 255 },
    [PAL_GOLD]              = { 255, 195,   0 },
    [PAL_DIM]               = { 105, 125, 180 },
    [PAL_DARK]              = {   5,   5,  18 },
    [PAL_INPUT_OFF]         = {  25,  30,  65 },
    [PAL_DAMAGE]            = { 255,  25,  45 },
    [PAL_RULE]              = {  45,  75, 165 },
    [PAL_GAME_OVER]         = { 255,  45,  75 },
    [PAL_BACKGROUND_TOP]    = {   4,   4,  22 },
    [PAL_BACKGROUND_BOTTOM] = {  18,  20,  65 }
};

static u32 palette_color(Platform *d, int id)
{
    const PaletteRGB *c = &PALETTE[id];
    return CALL(d, color, c->r, c->g, c->b);
}

static u32 palette_color_lift(Platform *d, int id, u32 r, u32 g, u32 b)
{
    const PaletteRGB *c = &PALETTE[id];
    return CALL(d, color, lift8(c->r, r), lift8(c->g, g), lift8(c->b, b));
}

static u32 palette_gradient(Platform *d, int top_id, int bottom_id, i32 y, i32 height)
{
    const PaletteRGB *top = &PALETTE[top_id];
    const PaletteRGB *bottom = &PALETTE[bottom_id];
    u32 r = (u32)top->r + ((u32)(bottom->r - top->r) * (u32)y) / (u32)height;
    u32 g = (u32)top->g + ((u32)(bottom->g - top->g) * (u32)y) / (u32)height;
    u32 b = (u32)top->b + ((u32)(bottom->b - top->b) * (u32)y) / (u32)height;
    return CALL(d, color, r, g, b);
}