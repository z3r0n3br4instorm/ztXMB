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

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[40]; };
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
{ // Original instruction at 0x0: TEX
precise vec4 a = (varying4).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x10: TEX
precise vec4 a = (varying4).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x20: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0x30: TEX
precise vec4 a = (varying3).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x40: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[5]).xyzw;
precise vec4 value = clamp((a * b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x60: TEX
precise vec4 a = (varying5).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x70: MAD
precise vec4 a = (readH(1)).xyzw;
precise vec4 b = (fc[8]).xyzw;
precise vec4 c = (readH(0)).xyzw;
precise vec4 value = clamp(fma(a, b, c), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x90: TEX
precise vec4 a = (varying5).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xa0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0xb0: TEX
precise vec4 a = (varying6).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xc0: MAD
precise vec4 a = (readH(1)).xyzw;
precise vec4 b = (fc[13]).xyzw;
precise vec4 c = (readH(0)).xyzw;
precise vec4 value = clamp(fma(a, b, c), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0xe0: TEX
precise vec4 a = (varying6).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xf0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0x100: TEX
precise vec4 a = (varying7).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x110: MAD
precise vec4 a = (readH(1)).xyzw;
precise vec4 b = (fc[18]).xyzw;
precise vec4 c = (readH(0)).xyzw;
precise vec4 value = clamp(fma(a, b, c), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x130: TEX
precise vec4 a = (varying7).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x140: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0x150: TEX
precise vec4 a = (varying8).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x160: MAD
precise vec4 a = (readH(1)).xyzw;
precise vec4 b = (fc[23]).xyzw;
precise vec4 c = (readH(0)).xyzw;
precise vec4 value = clamp(fma(a, b, c), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x180: TEX
precise vec4 a = (varying8).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x190: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0x1a0: TEX
precise vec4 a = (varying9).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1b0: MAD
precise vec4 a = (readH(1)).xyzw;
precise vec4 b = (fc[28]).xyzw;
precise vec4 c = (readH(0)).xyzw;
precise vec4 value = clamp(fma(a, b, c), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x1d0: TEX
precise vec4 a = (varying9).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1e0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0x1f0: TEX
precise vec4 a = (varying10).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x200: MAD
precise vec4 a = (readH(1)).xyzw;
precise vec4 b = (fc[33]).xyzw;
precise vec4 c = (readH(0)).xyzw;
precise vec4 value = clamp(fma(a, b, c), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x220: MOV
precise vec4 a = (fc[35]).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x240: TEX
precise vec4 a = (varying10).zwzz;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x250: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = clamp((a + b), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeH(2, value, enabled);
}
{ // Original instruction at 0x260: MAD
precise vec4 a = (readH(2)).xyzw;
precise vec4 b = (fc[39]).xyzw;
precise vec4 c = (readH(0)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
colour0 = readR(0);
colour1 = readR(2);
colour2 = readR(3);
colour3 = readR(4);
}
