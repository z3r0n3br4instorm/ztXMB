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

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[36]; };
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
layout(binding=13) uniform sampler2DRect tex13;
layout(binding=14) uniform sampler2DRect tex14;
layout(binding=15) uniform sampler2DRect tex15;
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
{ // Original instruction at 0x0: ADD
precise vec4 a = (gl_FragCoord).xxxy;
precise vec4 b = (fc[1]).xxxy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x20: MUL
precise vec4 a = (readR(0)).zwzz;
precise vec4 b = (fc[3]).xyxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x40: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
writeR(1, value, enabled);
}
{ // Original instruction at 0x50: ADD
precise vec4 a = (readR(0)).zwzz;
precise vec4 b = (fc[6]).xyxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x70: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[8]).xyxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x90: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xa0: MAD
precise vec4 a = (readR(0)).xxxy;
precise vec4 b = (fc[11]).zzzz;
precise vec4 c = (readR(1)).xxxy;
precise vec4 value = clamp(fma(a, b, c), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0xc0: MAD
precise vec4 a = (readR(0)).zwzz;
precise vec4 b = (fc[13]).xyxx;
precise vec4 c = (fc[13]).xyxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xe0: TEX
precise vec4 a = (readR(1)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xf0: ADD
precise vec4 a = (readH(0)).zwzz;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x100: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[17]).xxxx;
precise vec4 value = clamp((a * b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x120: TEX
precise vec4 a = (varying3).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x130: ADD
precise vec4 a = (readH(0)).yyyy;
precise vec4 b = (readH(0)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(3, value, enabled);
}
{ // Original instruction at 0x140: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (varying5).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x150: ADD
precise vec4 a = (readH(0)).xxxx;
precise vec4 b = (readH(0)).zzzz;
precise vec4 value = clamp(((a + b) * 4.0), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(4, value, enabled);
}
{ // Original instruction at 0x160: TEX
precise vec4 a = (gl_FragCoord).xyzw;
precise vec4 value = texture(tex13, textureCoordinate(13, a.xy));
bvec4 enabled = bvec4(true);
writeR(0, value, enabled);
}
{ // Original instruction at 0x170: MAD
precise vec4 a = (readH(3)).xyzw;
precise vec4 b = (fc[24]).xxxx;
precise vec4 c = (readH(4)).xyzw;
precise vec4 value = (fma(a, b, c) * 0.25);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x190: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[26]).xxxx;
precise vec4 value = clamp((a * b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(3, value, enabled);
}
{ // Original instruction at 0x1b0: MAD
precise vec4 a = (readH(3)).wwww;
precise vec4 b = (varying6).xyzw;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = (fma(a, b, c) * 8.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1c0: TEX
precise vec4 a = (readR(1)).xyzw;
precise vec4 value = texture(tex15, textureCoordinate(15, a.xy));
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1d0: MAX
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (readR(1)).yyyy;
precise vec4 value = clamp(max(a, b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(2, value, enabled);
}
{ // Original instruction at 0x1e0: MOV
precise vec4 a = (readR(1)).xyzw;
precise vec4 value = clamp(a, -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeH(2, value, enabled);
}
{ // Original instruction at 0x1f0: TEX
precise vec4 a = (readH(2)).zwzz;
precise vec4 value = texture(tex14, textureCoordinate(14, a.xy));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x200: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[33]).xxxx;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x220: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[35]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
colour0 = readR(0);
colour1 = readR(2);
colour2 = readR(3);
colour3 = readR(4);
}
