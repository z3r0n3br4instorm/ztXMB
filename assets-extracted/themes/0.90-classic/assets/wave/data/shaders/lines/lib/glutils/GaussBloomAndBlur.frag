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

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[212]; };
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
writeR(4, value, enabled);
}
{ // Original instruction at 0x10: ADD
precise vec4 a = (readR(4)).xxxy;
precise vec4 b = (fc[2]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x30: ADD
precise vec4 a = (readR(4)).xxxy;
precise vec4 b = (-(fc[4]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x50: TEX
precise vec4 a = (readR(4)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x60: ADD
precise vec4 a = (readR(4)).zwzz;
precise vec4 b = (fc[7]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x80: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x90: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[10]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xb0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xc0: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (-(fc[13]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xe0: MAX
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[15]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x100: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[17]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x120: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[19]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x140: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[21]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x160: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[23]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x180: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[25]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x1a0: TEX
precise vec4 a = (varying3).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x1b0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[28]).xxxx;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x1d0: MIN
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[30]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x1f0: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x200: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[33]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x220: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[35]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x240: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[37]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x260: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[39]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x280: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[41]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x2a0: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x2b0: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[44]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x2d0: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[46]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x2f0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[48]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x310: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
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
{ // Original instruction at 0x440: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[69]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x460: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x470: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[72]).zzzz;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x490: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[74]).zzzz;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x4b0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[76]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x4d0: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x4e0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x4f0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[80]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x510: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[82]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x530: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[84]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x550: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[86]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x570: MAX
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[88]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x590: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[90]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x5b0: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[92]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x5d0: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[94]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x5f0: MIN
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[96]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x610: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x620: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[99]).wwww;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x640: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x650: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[102]).xyxx;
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
writeR(3, value, enabled);
}
{ // Original instruction at 0x680: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[105]).wwww;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x6a0: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (-(fc[107]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x6c0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x6d0: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[110]).xxxx;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x6f0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(fc[112]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x710: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[114]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x730: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[116]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x750: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[118]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x770: MAX
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[120]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x790: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[122]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x7b0: MIN
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[124]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x7d0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x7e0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[127]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0x800: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[129]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x820: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x830: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (-(fc[132]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0x850: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x860: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x870: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[136]).yyyy;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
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
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[146]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x930: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[148]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x950: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (-(fc[150]).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x970: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[152]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x990: MIN
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[154]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x9b0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x9c0: TEX
precise vec4 a = (readR(5)).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0x9d0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[158]).yyyy;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xa00: TEX
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xa20: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(4, value, enabled);
}
{ // Original instruction at 0xa30: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (-(fc[164]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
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
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[174]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xaf0: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[176]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xb10: MIN
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[178]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xb30: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xb40: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[181]).zzzz;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0xb60: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[183]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xb80: TEX
precise vec4 a = (readR(2)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xb90: MAD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[186]).zzzz;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xbb0: ADD
precise vec4 a = (readR(5)).zwzz;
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
{ // Original instruction at 0xbe0: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(4)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xbf0: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (-(fc[192]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xc10: MAX
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[194]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xc30: MAD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[196]).wwww;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(2, value, enabled);
}
{ // Original instruction at 0xc50: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (-(fc[198]).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xc70: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[200]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xc90: MIN
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[202]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(3, value, enabled);
}
{ // Original instruction at 0xcb0: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[204]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xcd0: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[206]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xcf0: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[208]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xd10: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0xd20: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[211]).wwww;
precise vec4 c = (readR(0)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
colour0 = readR(0);
colour1 = readR(2);
colour2 = readR(3);
colour3 = readR(4);
}
