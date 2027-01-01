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

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[213]; };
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
precise vec4 a = (varying3).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x10: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[2]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x30: ADD
precise vec4 a = (readR(0)).xxxy;
precise vec4 b = (fc[4]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x50: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x60: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[7]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x80: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x90: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xa0: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (-(fc[11]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xc0: MAX
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[13]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xe0: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[15]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x100: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[17]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x120: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[19]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x140: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[21]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x160: TEX
precise vec4 a = (varying3).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x170: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[24]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x190: MIN
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[26]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x1b0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[28]).xxxx;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x1d0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[30]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x1f0: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x200: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[33]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x220: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[35]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x240: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[37]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x260: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[39]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x280: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[41]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x2a0: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[43]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x2c0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[45]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x2e0: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x2f0: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[48]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x310: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x320: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x330: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[52]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x350: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[54]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x370: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[56]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x390: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[58]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x3b0: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[60]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x3d0: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[62]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x3f0: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[64]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x410: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[66]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x430: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x440: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[69]).zzzz;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x460: ADD
precise vec4 a = (readR(5)).xyzw;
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
writeR(1, value, enabled);
}
{ // Original instruction at 0x490: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[74]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x4b0: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x4c0: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[77]).zzzz;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x4e0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x4f0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[80]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x510: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[82]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x530: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[84]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x550: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[86]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x570: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[88]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x590: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[90]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x5b0: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[92]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x5d0: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[94]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x5f0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x600: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[97]).wwww;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x620: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[99]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x640: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x650: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[102]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x670: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x680: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[105]).wwww;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x6a0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x6b0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[108]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x6d0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[110]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x6f0: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[112]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x710: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[114]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x730: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[116]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x750: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[118]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x770: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[120]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x790: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[122]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x7b0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x7c0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[125]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x7e0: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[127]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x800: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x810: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[130]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x830: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x840: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[133]).xxxx;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x860: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x870: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[136]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x890: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[138]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x8b0: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[140]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x8d0: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[142]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x8f0: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[144]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x910: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[146]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x930: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[148]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x950: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[150]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x970: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[152]).yyyy;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x990: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x9a0: MOV
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x9b0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[156]).yyyy;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x9d0: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[158]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x9f0: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xa00: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xa20: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xa30: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (-(fc[164]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xa50: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[166]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xa70: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[168]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xa90: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[170]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xab0: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[172]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xad0: MAX
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[174]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xaf0: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[176]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xb10: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[178]).zzzz;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xb30: MIN
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[180]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xb50: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xb60: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[183]).zzzz;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xb80: ADD
precise vec4 a = (readR(5)).zwzz;
precise vec4 b = (fc[185]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xba0: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xbb0: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[188]).xyxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xbd0: TEX
precise vec4 a = (readR(2)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0xbf0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(4)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xc00: MAD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[193]).wwww;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xc20: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (-(fc[195]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xc40: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[197]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xc60: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[199]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xc80: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[201]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xca0: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[203]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xcc0: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[205]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xce0: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[207]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xd00: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[209]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xd20: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xd30: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[212]).wwww;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
colour0 = readR(0);
colour1 = readR(2);
colour2 = readR(3);
colour3 = readR(4);
}
