#version 430 core

layout(origin_upper_left) in vec4 gl_FragCoord;
layout(location=0) in vec4 varying0;
layout(location=1) in vec4 varying1;
layout(location=2) in vec4 varying2;
layout(location=3) in vec4 varying3;
layout(location=4) in vec4 varying4;
layout(location=5) in vec4 varying5;
layout(location=6) in vec4 varying6;
layout(location=7) in vec4 varying7;
layout(location=8) in vec4 varying8;
layout(location=9) in vec4 varying9;
layout(location=10) in vec4 varying10;
layout(location=11) in vec4 varying11;
layout(location=12) in vec4 varying12;

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[109]; };
layout(location=0) out vec4 colour0;
layout(location=1) out vec4 colour1;
layout(location=2) out vec4 colour2;
layout(location=3) out vec4 colour3;

uvec4 registers[64];
vec4 readR(int n) { return uintBitsToFloat(registers[n]); }
vec4 readH(int n) {
    int i = (n & 1) * 2;
    return vec4(unpackHalf2x16(registers[n / 2][i]), unpackHalf2x16(registers[n / 2][i + 1]));
}
void writeR(int n, vec4 value, bvec4 mask) {
    for (int c = 0; c < 4; ++c) if (mask[c]) registers[n][c] = floatBitsToUint(value[c]);
}
void writeH(int n, vec4 value, bvec4 mask) {
    vec4 previous = readH(n);
    for (int c = 0; c < 4; ++c) if (mask[c]) previous[c] = value[c];
    int i = (n & 1) * 2;
    registers[n / 2][i] = packHalf2x16(previous.xy);
    registers[n / 2][i + 1] = packHalf2x16(previous.zw);
}

layout(binding=0) uniform sampler2D tex0;
layout(binding=1) uniform sampler2D tex1;
uniform vec4 textureTransform[16];
uniform vec2 texturePeriod[16];
vec2 textureCoordinate(int unit, vec2 coordinate) {
    vec2 period = texturePeriod[unit];
    if (period.x > 0.0) coordinate = mod(coordinate, period);
    return fma(coordinate, textureTransform[unit].xy, textureTransform[unit].zw);
}
void main() {
for (int i=0; i<64; ++i) registers[i] = uvec4(0u);
vec4 cc[2]; cc[0]=vec4(0.0); cc[1]=vec4(0.0);
registers[1].z = floatBitsToUint(gl_FragCoord.z);
{ // Original instruction at 0x0: MOV
precise vec4 a = (varying3).xxxy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x10: TEX
precise vec4 a = (varying3).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x20: ADD
precise vec4 a = (readR(4)).zwzz;
precise vec4 b = (fc[3]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x40: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (-(fc[5]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x60: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x70: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x80: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[9]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xa0: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xb0: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xc0: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[13]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xe0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[15]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x100: ADD
precise vec4 a = (readR(4)).xxxy;
precise vec4 b = (fc[17]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x120: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x130: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x140: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (-(fc[21]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x160: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x180: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[25]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x1a0: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x1b0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x1c0: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x1d0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[30]).zzzz;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x1f0: TEX
precise vec4 a = (varying3).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x200: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[33]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x220: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x230: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x240: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[37]).zzzz;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x260: ADD
precise vec4 a = (readR(4)).zwzz;
precise vec4 b = (-(fc[39]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x280: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[41]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x2a0: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x2b0: ADD
precise vec4 a = (readR(4)).zwzz;
precise vec4 b = (fc[44]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x2d0: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x2e0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x2f0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[48]).wwww;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x310: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x320: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x330: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x340: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[53]).wwww;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x360: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (-(fc[55]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x380: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x390: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x3a0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x3b0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[60]).xxxx;
precise vec4 c = (readR(0)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x3d0: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x3e0: ADD
precise vec4 a = (readR(4)).xxxy;
precise vec4 b = (-(fc[63]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x400: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x410: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x420: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[67]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x440: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[69]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x460: ADD
precise vec4 a = (readR(4)).xxxy;
precise vec4 b = (fc[71]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x480: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x490: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x4a0: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x4b0: MAD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[76]).yyyy;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x4d0: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x4e0: ADD
precise vec4 a = (readR(4)).zwzz;
precise vec4 b = (-(fc[79]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x500: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x510: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x520: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[83]).yyyy;
precise vec4 c = (readR(0)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x540: ADD
precise vec4 a = (readR(5)).xxxy;
precise vec4 b = (-(fc[85]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x560: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x570: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x580: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x590: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x5a0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[91]).wwww;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x5d0: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x5e0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x5f0: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x600: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[97]).zzzz;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x630: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x640: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x650: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x660: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[103]).wwww;
precise vec4 c = (readR(0)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x690: TEX
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x6a0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x6b0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[108]).zzzz;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
colour0 = readR(0);
colour1 = readR(2);
colour2 = readR(3);
colour3 = readR(4);
}
