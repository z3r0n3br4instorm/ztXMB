/* Stand-in for the measured ribbon (wave.c) when the parameters of the
 * original are not installed. The ribbon is a sheet Y(x, z) made of a few travelling sines, looked at
 * along z. Where the sheet turns edge-on to the viewer (dY/dz near 0) more of
 * it lies behind one pixel, so it gets brighter: that gives the silky folds
 * with one sharp and one soft side. Slopes are analytic, so the mesh can stay
 * coarse. Cost: two passes over a 10k-vertex mesh and one cheap fill. */
#include "ribbon.h"
#include "anim.h"
#include "metrics.h"
#include <math.h>
#include <stdlib.h>
#include <glib.h>

#define NX 192
#define NZ 48

static struct {
    GLuint bg, ribbon, spark, quad_vbo, mesh_vbo, mesh_ibo, spark_vbo;
    GLint bg_top, bg_bottom, bg_alpha, bg_mix, bg_fade, bg_tex;
    GLint r_t, r_col, r_shape;
    GLint s_t, s_col, s_px, s_shape;
    int indices;
} W;

/* p: x in clip space, z in 0..1. Returns Y, dY/dx, dY/dz. */
#define SHEET \
    "uniform highp float t; uniform highp vec4 shape;\n" \
    "highp vec3 sheet(highp vec2 p) {\n" \
    "  highp float o = shape.y; highp vec3 r = vec3(0.0); highp float a;\n" \
    "  a = 1.55 * p.x + 0.9 * p.y + t * 0.21 + o;\n" \
    "  r += 0.235 * vec3(sin(a), 1.55 * cos(a), 0.9 * cos(a));\n" \
    "  a = 2.70 * p.x - 2.6 * p.y - t * 0.17 + 1.3 + o * 1.7;\n" \
    "  r += 0.105 * vec3(sin(a), 2.70 * cos(a), -2.6 * cos(a));\n" \
    "  a = 4.30 * p.x + 4.4 * p.y + t * 0.29 + 4.0 + o * 0.6;\n" \
    "  r += 0.040 * vec3(sin(a), 4.30 * cos(a), 4.4 * cos(a));\n" \
    "  a = 0.80 * p.x + 6.8 * p.y - t * 0.23 + 2.2 + o * 2.3;\n" \
    "  r += 0.030 * vec3(sin(a), 0.80 * cos(a), 6.8 * cos(a));\n" \
    "  r.x += shape.x + (p.y - 0.5) * shape.z; r.z += shape.z;\n" \
    "  return r; }\n"

bool ribbon_init(void)
{
    static const char *const a_pos[] = {"pos", NULL};
    static const char *const a_seed[] = {"seed", NULL};
    W.bg = gfx_program(
        "attribute vec2 pos; varying vec2 p; void main() { p = pos * 0.5 + 0.5;\n"
        "  gl_Position = vec4(pos, 0.0, 1.0); }\n",
        "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
        "uniform vec3 top, bottom; uniform float alpha, mixn, fade, tex; varying vec2 p;\n"
        "uniform sampler2D day, night;\n"
        /* 64x32 stretched over the screen: a cubic B-spline from four
         * bilinear fetches, so that neither texels nor 8-bit steps show. */
        "vec3 grad(sampler2D s, vec2 uv) { vec2 z = vec2(64.0, 32.0);\n"
        "  vec2 q = uv * z - 0.5, f = fract(q), i = q - f, g = 1.0 - f;\n"
        "  vec2 w0 = g * g * g / 6.0, w3 = f * f * f / 6.0;\n"
        "  vec2 w1 = 2.0 / 3.0 - 0.5 * f * f * (2.0 - f), a = w0 + w1, b = 1.0 - a;\n"
        "  vec2 u = (i - 0.5 + w1 / a) / z, v = (i + 1.5 + w3 / b) / z;\n"
        "  return (texture2D(s, u).rgb * a.x + texture2D(s, vec2(v.x, u.y)).rgb * b.x) * a.y\n"
        "    + (texture2D(s, vec2(u.x, v.y)).rgb * a.x + texture2D(s, v).rgb * b.x) * b.y; }\n"
        "void main() {\n"
        "  float k = clamp((1.0 - p.y) * 0.86 + p.x * 0.14, 0.0, 1.0);\n"
        "  k = k * k * (3.0 - 2.0 * k);\n"
        "  vec3 c = mix(top, bottom, k);\n"
        "  vec2 d = (p - vec2(0.62, 0.30)) * vec2(1.0, 1.25);\n"
        "  c += bottom * 0.22 * exp(-dot(d, d) * 4.5);\n"
        "  if (tex > 0.5) { vec2 uv = vec2(p.x, 1.0 - p.y);\n"
        "    c = mix(grad(day, uv), grad(night, uv), mixn); }\n"
        "  c *= fade;\n"
        /* Dither: these gradients are wide, 8 bits show steps. */
        "  float n = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));\n"
        "  c += (n - 0.5) / 255.0;\n"
        "  gl_FragColor = vec4(clamp(c, 0.0, 1.0) * alpha, alpha); }\n",
        a_pos);
    W.ribbon = gfx_program(
        SHEET
        "attribute vec2 pos; varying highp vec3 slope; varying mediump vec2 q;\n"
        "void main() { vec3 s = sheet(pos); slope = vec3(s.yz, 0.0); q = pos;\n"
        "  gl_Position = vec4(pos.x, s.x, 0.0, 1.0); }\n",
        "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
        "varying highp vec3 slope; varying mediump vec2 q; uniform vec4 col;\n"
        "void main() {\n"
        "  float yz = slope.y;\n"
        "  float edge = 0.115 / sqrt(0.0135 * (1.0 + slope.x * slope.x) + yz * yz);\n"
        "  float c = 0.10 + 0.90 * edge * edge;\n"
        /* The two free borders of the sheet must not show as lines. */
        "  c *= smoothstep(0.0, 0.22, q.y) * smoothstep(1.0, 0.70, q.y);\n"
        "  c *= 0.78 + 0.22 * sin(q.x * 1.7 + 0.6);\n"
        "  float a = c * col.a;\n"
        "  gl_FragColor = vec4(col.rgb * a, 0.0); }\n",
        a_pos);
    W.spark = gfx_program(
        SHEET
        "attribute vec4 seed; uniform float px; varying mediump float glow;\n"
        "void main() {\n"
        "  highp float x = fract(seed.x + t * (0.004 + 0.010 * seed.z)) * 2.2 - 1.1;\n"
        "  highp float y = sheet(vec2(x, seed.y)).x + (seed.w - 0.5) * 0.34\n"
        "    + 0.03 * sin(t * (0.3 + seed.z) + seed.w * 40.0);\n"
        "  float tw = sin(t * (0.5 + 1.6 * seed.w) + seed.x * 97.0);\n"
        "  tw = max(tw, 0.0); glow = tw * tw * tw * (0.35 + 0.65 * seed.z);\n"
        "  gl_Position = vec4(x, y, 0.0, 1.0);\n"
        "  gl_PointSize = px * (2.0 + 5.0 * seed.z * seed.w); }\n",
        "precision mediump float; varying mediump float glow; uniform vec4 col;\n"
        "void main() { vec2 d = gl_PointCoord * 2.0 - 1.0;\n"
        "  float r = max(1.0 - dot(d, d), 0.0);\n"
        "  float a = r * r * glow * col.a; gl_FragColor = vec4(col.rgb * a, 0.0); }\n",
        a_seed);
    if (!W.bg || !W.ribbon || !W.spark)
        return false;
    W.bg_top = glGetUniformLocation(W.bg, "top");
    W.bg_bottom = glGetUniformLocation(W.bg, "bottom");
    W.bg_alpha = glGetUniformLocation(W.bg, "alpha");
    W.bg_mix = glGetUniformLocation(W.bg, "mixn");
    W.bg_fade = glGetUniformLocation(W.bg, "fade");
    W.bg_tex = glGetUniformLocation(W.bg, "tex");
    glUseProgram(W.bg);
    glUniform1i(glGetUniformLocation(W.bg, "night"), 1);
    W.r_t = glGetUniformLocation(W.ribbon, "t");
    W.r_col = glGetUniformLocation(W.ribbon, "col");
    W.r_shape = glGetUniformLocation(W.ribbon, "shape");
    W.s_t = glGetUniformLocation(W.spark, "t");
    W.s_col = glGetUniformLocation(W.spark, "col");
    W.s_shape = glGetUniformLocation(W.spark, "shape");
    W.s_px = glGetUniformLocation(W.spark, "px");

    static const float full[] = {-1, -1, 3, -1, -1, 3};
    glGenBuffers(1, &W.quad_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, W.quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof full, full, GL_STATIC_DRAW);

    int nv = (NX + 1) * (NZ + 1);
    float *v = g_new(float, nv * 2), *o = v;
    for (int z = 0; z <= NZ; z++)
        for (int x = 0; x <= NX; x++) {
            *o++ = (float)x / NX * 2.1f - 1.05f;
            *o++ = (float)z / NZ;
        }
    glGenBuffers(1, &W.mesh_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, W.mesh_vbo);
    glBufferData(GL_ARRAY_BUFFER, nv * 2 * sizeof(float), v, GL_STATIC_DRAW);
    g_free(v);

    W.indices = NX * NZ * 6;
    GLushort *idx = g_new(GLushort, W.indices), *i = idx;
    for (int z = 0; z < NZ; z++)
        for (int x = 0; x < NX; x++) {
            GLushort a = z * (NX + 1) + x, b = a + 1, c = a + NX + 1, d = c + 1;
            *i++ = a, *i++ = b, *i++ = c, *i++ = b, *i++ = d, *i++ = c;
        }
    glGenBuffers(1, &W.mesh_ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, W.mesh_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, W.indices * sizeof *idx, idx, GL_STATIC_DRAW);
    g_free(idx);

    float seed[SPARKLES * 4];
    GRand *rnd = g_rand_new_with_seed(20061111);
    for (int k = 0; k < SPARKLES * 4; k++)
        seed[k] = g_rand_double(rnd);
    g_rand_free(rnd);
    glGenBuffers(1, &W.spark_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, W.spark_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof seed, seed, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    return true;
}

/* Ribbon brightness by hour, cross-faded like the original's presets. */
static float preset_brightness(float h)
{
    const float n = M.WAVE_NIGHT, y = M.WAVE_DAWN, d = M.WAVE_DAY, k = M.WAVE_DUSK;
    const float key[][2] = {{0, n}, {1, n}, {5, y}, {7, y}, {11, d}, {13, d}, {17, k}, {19, k}, {23, n}, {24, n}};
    for (unsigned i = 1; i < G_N_ELEMENTS(key); i++)
        if (h <= key[i][0])
            return lerpf(key[i - 1][1], key[i][1], (h - key[i - 1][0]) / (key[i][0] - key[i - 1][0]));
    return n;
}

static float lerp1(float c) { return c + (1 - c) * 0.72f; } /* towards white */

static void only_attrib0(int size)
{
    glEnableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glVertexAttribPointer(0, size, GL_FLOAT, GL_FALSE, 0, NULL);
}

void ribbon_draw(int h, double time, const WaveLook *look)
{
    gfx_flush();
    /* highp floats lose precision after hours; all periods are far shorter. */
    float t = (float)fmod(time, 36000.0);
    float fade = look->fade * (1 - wave_start_weight(look, "gameboot3")), alpha = look->alpha;
    float bright = preset_brightness(look->hour) * (0.35f + 0.65f * fade);

    Color c = look->base;
    float l = look->level;
    bool tex = look->day && look->night;
    glUseProgram(W.bg);
    if (tex) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, look->night->id);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, look->day->id);
    }
    if (alpha >= 1)
        glDisable(GL_BLEND);
    glUniform3f(W.bg_top, c.r * 0.30f * l, c.g * 0.30f * l, c.b * 0.30f * l);
    glUniform3f(W.bg_bottom, c.r * 0.98f * l, c.g * 0.98f * l, c.b * 0.98f * l);
    glUniform1f(W.bg_alpha, alpha);
    glUniform1f(W.bg_mix, look->night_mix);
    glUniform1f(W.bg_fade, fade);
    glUniform1f(W.bg_tex, tex);
    glBindBuffer(GL_ARRAY_BUFFER, W.quad_vbo);
    only_attrib0(2);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_BLEND);

    /* Light is only ever added, as in the original (additive, Fresnel). */
    float wl = bright * alpha * M.WAVE_ALPHA;
    float r = tex ? 1 : lerp1(c.r), g = tex ? 1 : lerp1(c.g), b = tex ? 1 : lerp1(c.b);
    glUseProgram(W.ribbon);
    glUniform1f(W.r_t, t);
    glBindBuffer(GL_ARRAY_BUFFER, W.mesh_vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, W.mesh_ibo);
    only_attrib0(2);
    glUniform4f(W.r_col, r, g, b, wl);
    glUniform4f(W.r_shape, M.WAVE_CENTRE, 0, 0.16f, 0);
    glDrawElements(GL_TRIANGLES, W.indices, GL_UNSIGNED_SHORT, NULL);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    glUseProgram(W.spark);
    glUniform1f(W.s_t, t);
    glUniform4f(W.s_shape, M.WAVE_CENTRE, 0, 0.16f, 0);
    glUniform1f(W.s_px, h / 1080.0f);
    glUniform4f(W.s_col, 1, 1, 1, 0.75f * bright * alpha);
    glBindBuffer(GL_ARRAY_BUFFER, W.spark_vbo);
    only_attrib0(4);
    glDrawArrays(GL_POINTS, 0, SPARKLES);
    glBindTexture(GL_TEXTURE_2D, 0);
    gfx_dirty();
}
