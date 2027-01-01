#include "text.h"
#include "util.h"
#include "app.h"
#include "metrics.h"
#include <fontconfig/fontconfig.h>
#include <fontconfig/fcfreetype.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <string.h>

typedef struct { Text t; double used; } Entry;

static struct {
    PangoContext *ctx;
    char *family;
    char *badge_family;
    int badge_weight;
    int weight;
    float scale;   /* of the screen: shadow and glow do not follow the text size */
    GHashTable *cache;
    double last_sweep;
} T;

static void entry_free(void *p)
{
    Entry *e = p;
    gfx_free(&e->t.tex);
    gfx_free(&e->t.glow);
    g_free(e);
}

static bool add_font(GString *families, const char *file)
{
    FcPattern *pat = file ? FcFreeTypeQuery((const FcChar8 *)file, 0, NULL, NULL) : NULL;
    FcChar8 *fam;
    bool ok = pat && FcPatternGetString(pat, FC_FAMILY, 0, &fam) == FcResultMatch &&
              FcConfigAppFontAddFile(NULL, (const FcChar8 *)file);
    if (ok)
        g_string_append_printf(families, "%s, ", (const char *)fam);
    if (pat)
        FcPatternDestroy(pat);
    return ok;
}

void text_scale(float s) { T.scale = s; }

/* Radius of the three box passes of blur_a8() for a Gaussian. */
static int radius(float sigma)
{
    return MAX(1, (int)lroundf((sqrtf(4 * sigma * sigma + 1) - 1) / 2));
}

void text_init(void)
{
    T.scale = 1;
    /* The extracted fonts by exact file, in the order of the original's font
     * set [measured: firmware font set 0x219, video]: Latin first, then what has the characters it
     * lacks. Only these are added: with their light and bold sisters present,
     * fontconfig may pick one of those. */
    static const char *const fallback[][2] = {
        {"font.fallback.1", "fonts/SCE-PS3-NR-R-JPN.ttf"}, {"font.fallback.2", "fonts/SCE-PS3-YG-R-KOR.ttf"},
        {"font.fallback.3", "fonts/SCE-PS3-NR-R-EXT.ttf"}, {"font.fallback.4", "fonts/SCE-PS3-DH-R-CGB.ttf"}};
    GString *asset = g_string_new(NULL);
    char *latin = asset_path("fonts/SCE-PS3-RD-R-LATIN2.ttf");
    if (!latin || !add_font(asset, latin)) {
        g_free(latin);
        latin = asset_role("font.ui");
        add_font(asset, latin);
    }
    g_free(latin);
    for (unsigned i = 0; i < G_N_ELEMENTS(fallback); i++) {
        char *file = asset_role(fallback[i][0]);
        if (!file)
            file = asset_path(fallback[i][1]);
        add_font(asset, file);
        g_free(file);
    }
    char *chosen = config_str("font", "");
    if (*chosen)
        T.family = g_strdup(chosen);
    else
        T.family = g_strconcat(asset->str, asset->len ? "Noto Sans, sans-serif" : "Noto Sans, Open Sans, sans-serif", NULL);
    g_free(chosen);
    g_string_free(asset, TRUE);
    T.weight = PANGO_WEIGHT_NORMAL;

    /* Dedicated New Rodin Bold family for format badges (AAC, MP3, FLAC, WAV, etc.). */
    char *nr_bold = asset_path("fonts/SCE-PS3-NR-B-JPN.ttf");
    if (nr_bold)
        FcConfigAppFontAddFile(NULL, (const FcChar8 *)nr_bold);
    T.badge_family = g_strdup("SCE-PS3 NewRodin JPN Bold, SCE-PS3 NewRodin JPN, Noto Sans, sans-serif");
    T.badge_weight = PANGO_WEIGHT_BOLD;
    g_free(nr_bold);

    /* Not the default one of macOS, which does not know fonts added to fontconfig. */
    PangoFontMap *map = pango_cairo_font_map_new_for_font_type(CAIRO_FONT_TYPE_FT);
    if (!map)
        map = pango_cairo_font_map_new();
    T.ctx = pango_font_map_create_context(map);
    g_object_unref(map);
    pango_cairo_context_set_resolution(T.ctx, 72);
    pango_context_set_round_glyph_positions(T.ctx, FALSE);
    cairo_font_options_t *fo = cairo_font_options_create();
    cairo_font_options_set_antialias(fo, CAIRO_ANTIALIAS_GRAY);
    cairo_font_options_set_hint_style(fo, CAIRO_HINT_STYLE_NONE);
    cairo_font_options_set_hint_metrics(fo, CAIRO_HINT_METRICS_OFF);
    pango_cairo_context_set_font_options(T.ctx, fo);
    cairo_font_options_destroy(fo);
    T.cache = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, entry_free);
}

/* White text on a soft black shadow; the glow is a second, blurred texture. */
static void rasterise(Text *t, PangoLayout *l)
{
    PangoRectangle r; /* x: where a centred paragraph starts */
    pango_layout_get_extents(l, NULL, &r);
    t->w = (float)r.width / PANGO_SCALE;
    t->h = (float)r.height / PANGO_SCALE;
    t->base = (float)pango_layout_get_baseline(l) / PANGO_SCALE;
    t->pad = (int)ceilf(M.GLOW_SOFT * 3 * T.scale) + 2;
    int w = (int)ceilf(t->w) + 2 * t->pad, h = (int)ceilf(t->h) + 2 * t->pad;
    w = MIN(w, 8192);
    h = MIN(h, 8192);
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(s);
    cairo_set_source_rgb(cr, 1, 1, 1);
    /* Whole-pixel baseline: crisp stems without hinting. */
    cairo_move_to(cr, t->pad - (float)r.x / PANGO_SCALE, t->pad + roundf(t->base) - t->base);
    pango_cairo_show_layout(cr, l);
    cairo_destroy(cr);
    cairo_surface_flush(s);
    uint8_t *d = cairo_image_surface_get_data(s);
    int stride = cairo_image_surface_get_stride(s);

    uint8_t *a = g_malloc((size_t)w * h), *g = g_malloc((size_t)w * h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            a[y * w + x] = g[y * w + x] = d[y * stride + x * 4 + 3];
    blur_a8(a, w, h, radius(M.SHADOW_SOFT * T.scale));
    blur_a8(g, w, h, radius(M.GLOW_SOFT * T.scale));
    int ox = MAX(1, (int)lroundf(M.SHADOW_X * T.scale)), oy = MAX(1, (int)lroundf(M.SHADOW_Y * T.scale));
    for (int y = h - 1; y >= 0; y--)
        for (int x = w - 1; x >= 0; x--) {
            uint8_t *p = d + y * stride + x * 4;
            int sh = y >= oy && x >= ox ? (int)(a[(y - oy) * w + x - ox] * M.SHADOW_ALPHA) : 0;
            p[3] = p[3] + sh * (255 - p[3]) / 255; /* black: colour unchanged */
        }
    t->tex = gfx_upload(d, w, h, stride, false);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int v = MIN(255, (int)(g[y * w + x] * M.GLOW_GAIN));
            memset(d + y * stride + x * 4, v, 4);
        }
    t->glow = gfx_upload(d, w, h, stride, false);
    g_free(a);
    g_free(g);
    cairo_surface_destroy(s);
}

const Text *text_get(const char *s, float px, float max_w, int lines, Align align)
{
    char *key = g_strdup_printf("%.2f/%.0f/%d/%d/%s", px, max_w, lines, align, s);
    Entry *e = g_hash_table_lookup(T.cache, key);
    if (e) {
        g_free(key);
    } else {
        e = g_new0(Entry, 1);
        PangoLayout *l = pango_layout_new(T.ctx);
        PangoFontDescription *f = pango_font_description_new();
        pango_font_description_set_family(f, T.family);
        pango_font_description_set_weight(f, T.weight);
        pango_font_description_set_absolute_size(f, px * PANGO_SCALE);
        pango_layout_set_font_description(l, f);
        pango_font_description_free(f);
        /* File names need not be UTF-8, nor free of line breaks. */
        char *ok = g_utf8_make_valid(s, -1);
        if (lines <= 1)
            g_strdelimit(ok, "\n\r\t", ' ');
        pango_layout_set_text(l, ok, -1);
        g_free(ok);
        pango_layout_set_single_paragraph_mode(l, lines <= 1);
        if (max_w > 0) {
            if (lines > 1) {
                pango_layout_set_width(l, max_w * PANGO_SCALE);
                pango_layout_set_wrap(l, PANGO_WRAP_WORD_CHAR);
                pango_layout_set_height(l, -lines);
                pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
                pango_layout_set_line_spacing(l, 1.15f);
                pango_layout_set_alignment(l, align == ALIGN_CENTER ? PANGO_ALIGN_CENTER
                                              : align == ALIGN_RIGHT ? PANGO_ALIGN_RIGHT
                                                                     : PANGO_ALIGN_LEFT);
            } else {
                int w;
                pango_layout_get_size(l, &w, NULL);
                if (w > max_w * PANGO_SCALE) {
                    pango_layout_set_width(l, max_w * PANGO_SCALE);
                    pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
                }
            }
        }
        rasterise(&e->t, l);
        g_object_unref(l);
        g_hash_table_insert(T.cache, key, e);
    }
    e->used = app.now;
    return &e->t;
}

float text_draw_ex(const char *s, float px, float scale, float x, float y, float max_w,
                   Align align, Color c, float glow)
{
    if (!s || !*s || c.a <= 0.002f)
        return 0;
    const Text *t = text_get(s, px, max_w, 1, ALIGN_LEFT);
    float w = t->w * scale;
    if (align == ALIGN_CENTER)
        x -= w / 2;
    else if (align == ALIGN_RIGHT)
        x -= w;
    /* 0.36 em: half the height of the capitals. */
    float top = y + 0.36f * px * scale - (t->pad + roundf(t->base)) * scale;
    float left = x - t->pad * scale;
    if (scale == 1.0f) { /* at rest: whole pixels, so that it is sharp */
        top = roundf(top);
        left = roundf(left);
    }
    gfx_tex(&t->tex, left, top, t->tex.w * scale, t->tex.h * scale, c);
    /* Over the text, which stays white, so that it also covers the shadow. */
    if (glow > 0)
        gfx_tex(&t->glow, left, top, t->glow.w * scale, t->glow.h * scale,
                (Color){1, 1, 1, glow * c.a});
    return w;
}

float text_draw(const char *s, float px, float x, float y, float max_w, Align align, Color c)
{
    return text_draw_ex(s, px, 1, x, y, max_w, align, c, 0);
}

const Text *text_get_badge(const char *s, float px)
{
    char *key = g_strdup_printf("badge/%.2f/%s", px, s);
    Entry *e = g_hash_table_lookup(T.cache, key);
    if (e) {
        g_free(key);
    } else {
        e = g_new0(Entry, 1);
        PangoLayout *l = pango_layout_new(T.ctx);
        PangoFontDescription *f = pango_font_description_new();
        pango_font_description_set_family(f, T.badge_family ? T.badge_family : T.family);
        pango_font_description_set_weight(f, T.badge_weight ? T.badge_weight : PANGO_WEIGHT_BOLD);
        pango_font_description_set_absolute_size(f, px * PANGO_SCALE);
        pango_layout_set_font_description(l, f);
        pango_font_description_free(f);
        char *ok = g_utf8_make_valid(s, -1);
        g_strdelimit(ok, "\n\r\t", ' ');
        pango_layout_set_text(l, ok, -1);
        g_free(ok);
        pango_layout_set_single_paragraph_mode(l, TRUE);
        PangoAttrList *attrs = pango_attr_list_new();
        pango_attr_list_insert(attrs, pango_attr_letter_spacing_new((int)(1.6f * PANGO_SCALE)));
        pango_layout_set_attributes(l, attrs);
        pango_attr_list_unref(attrs);
        rasterise(&e->t, l);
        g_object_unref(l);
        g_hash_table_insert(T.cache, key, e);
    }
    e->used = app.now;
    return &e->t;
}

float text_draw_badge(const char *s, float px, float x, float y, Align align, Color c)
{
    if (!s || !*s || c.a <= 0.002f)
        return 0;
    const Text *t = text_get_badge(s, px);
    if (align == ALIGN_CENTER)
        x -= t->w / 2;
    else if (align == ALIGN_RIGHT)
        x -= t->w;
    float top = roundf(y + 0.36f * px - (t->pad + roundf(t->base)));
    float left = roundf(x - t->pad);
    gfx_tex(&t->tex, left, top, t->tex.w, t->tex.h, c);
    return t->w;
}

static gboolean stale(void *k, void *v, void *u)
{
    (void)k, (void)u;
    return app.now - ((Entry *)v)->used > 8;
}

void text_collect(double now)
{
    if (now - T.last_sweep < 2)
        return;
    T.last_sweep = now;
    if (g_hash_table_size(T.cache) > 150)
        g_hash_table_foreach_remove(T.cache, stale, NULL);
}
