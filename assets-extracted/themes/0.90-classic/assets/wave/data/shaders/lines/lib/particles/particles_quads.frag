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

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[123]; };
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
precise vec4 a = (fc[1]).yyyy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x20: MOV
precise vec4 a = (fc[3]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x40: MOV
precise vec4 a = (fc[5]).yyyy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x60: MOV
precise vec4 a = (fc[7]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x80: MOV
precise vec4 a = (varying10).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x90: MOV
precise vec4 a = (fc[10]).yyyy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xb0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[12]).xxxx;
precise vec4 c = (fc[12]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xd0: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xe0: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[15]).wwww;
precise vec4 c = (-(fc[15]).wwww);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x100: MOV
precise vec4 a = (varying8).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x110: ADD
precise vec4 a = (readR(0)).yyyy;
precise vec4 b = (fc[18]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x130: ADD
precise vec4 a = (-(readR(1)).xyzw);
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x140: LG2
precise vec4 a = (readR(1)).wwww;
precise vec4 value = vec4(log2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x150: ADD
precise vec4 a = (readR(0)).xxxx;
precise vec4 b = (fc[22]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x170: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[24]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x190: MOV
precise vec4 a = (fc[26]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1b0: LG2
precise vec4 a = (readR(0)).zzzz;
precise vec4 value = vec4(log2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1c0: ADD
precise vec4 a = (-(readR(1)).xyzw);
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1d0: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[30]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1f0: DP3
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = vec4(dot(a.xyz, b.xyz));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x200: DIVSQ
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(0)).zzzz;
precise vec4 value = (a * inversesqrt(b.x));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x210: DP3
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = vec4(dot(a.xyz, b.xyz));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x220: DIVSQ
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(2)).wwww;
precise vec4 value = (a * inversesqrt(b.x));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x230: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x240: LG2
precise vec4 a = (readR(3)).wwww;
precise vec4 value = vec4(log2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x260: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x270: DP3
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = vec4(dot(a.xyz, b.xyz));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x280: EX2
precise vec4 a = (readR(1)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x290: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[42]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x2b0: EX2
precise vec4 a = (readR(1)).xyzw;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x2c0: MOV
precise vec4 a = (varying7).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x2d0: DP3
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = vec4(dot(a.xyz, b.xyz));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x2e0: DIVSQ
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(3)).zzzz;
precise vec4 value = (a * inversesqrt(b.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x2f0: DP3
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(0)).xyzw;
precise vec4 value = vec4(dot(a.xyz, b.xyz));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x300: LG2
precise vec4 a = abs((readR(1)).wwww);
precise vec4 value = vec4(log2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x310: MUL
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (fc[50]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x330: MOV
precise vec4 a = (varying5).xxxy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x340: EX2
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x350: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(0)).zzzz;
precise vec4 value = clamp((a + b), 0.0, 1.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x360: ADD
precise vec4 a = (varying3).xyzw;
precise vec4 b = (fc[55]).xxxx;
precise vec4 value = clamp(((a + b) * 2.0), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeH(0, value, enabled);
}
{ // Original instruction at 0x380: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[57]).xxxx;
precise vec4 c = (fc[57]).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x3a0: MUL
precise vec4 a = (readR(0)).yyyy;
precise vec4 b = (fc[59]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x3c0: DP2
precise vec4 a = (readH(0)).xyzw;
precise vec4 b = (readH(0)).xyzw;
precise vec4 value = clamp(vec4(dot(a.xy, b.xy)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeH(2, value, enabled);
}
{ // Original instruction at 0x3d0: ADD
precise vec4 a = (-(readR(1)).wwww);
precise vec4 b = (fc[62]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x3f0: ADD
precise vec4 a = (-(readR(0)).xxxx);
precise vec4 b = (readR(1)).wwww;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x400: EX2
precise vec4 a = (readR(1)).zzzz;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x410: MOV
precise vec4 a = (fc[66]).yyyy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x430: DIVSQ
precise vec4 a = abs((readH(2)).xyzw);
precise vec4 b = (readH(2)).zzzz;
precise vec4 value = clamp((a * inversesqrt(b.x)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeH(2, value, enabled);
}
{ // Original instruction at 0x440: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[69]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x470: ADD
precise vec4 a = (readH(2)).zzzz;
precise vec4 b = (-(readR(0)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x480: MAD
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (readR(1)).xyzw;
precise vec4 c = (fc[73]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x4a0: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[75]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x4c0: DIV
precise vec4 a = (readR(0)).xxxx;
precise vec4 b = (readR(0)).yyyy;
precise vec4 value = clamp((a / b.x), 0.0, 1.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x4d0: MUL
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (readR(3)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x4e0: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = (a * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x4f0: ADD
precise vec4 a = (-(readR(3)).wwww);
precise vec4 b = (fc[80]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x510: RSQ
precise vec4 a = (readR(2)).wwww;
precise vec4 value = vec4(inversesqrt(abs(a.x)));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x520: MAD
precise vec4 a = (-(readR(1)).xyzw);
precise vec4 b = (readR(0)).xyzw;
precise vec4 c = (fc[83]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x540: MUL
precise vec4 a = (readR(1)).zzzz;
precise vec4 b = (fc[85]).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x560: DIV
precise vec4 a = (fc[87]).zzzz;
precise vec4 b = (readR(0)).xyzw;
precise vec4 value = (a / b.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x580: MUL
precise vec4 a = (-(readR(0)).yyyy);
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x590: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[90]).zzzz;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x5b0: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[92]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x5d0: DIV
precise vec4 a = (readR(1)).yyyy;
precise vec4 b = (readR(0)).xyzw;
precise vec4 value = (a / b.x);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x5e0: MUL
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x5f0: ADD
precise vec4 a = (readR(0)).xxxx;
precise vec4 b = (fc[96]).zzzz;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x610: MAD
precise vec4 a = abs((readR(1)).xxxx);
precise vec4 b = (fc[98]).wwww;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x630: EX2
precise vec4 a = (readR(1)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x640: DIV
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).wwww;
precise vec4 value = (a / b.x);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x650: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(fc[102]).wwww);
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x670: MUL
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (fc[104]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x690: ADD
precise vec4 a = (-(readR(0)).yyyy);
precise vec4 b = (-(readR(0)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x6a0: MAD
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (readR(1)).xyzw;
precise vec4 c = (readR(0)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x6b0: EX2
precise vec4 a = (readR(0)).zzzz;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x6c0: ADD
precise vec4 a = (readR(0)).yyyy;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x6d0: MUL
precise vec4 a = (readR(1)).yyyy;
precise vec4 b = (fc[110]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x6f0: EX2
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x700: MUL
precise vec4 a = (readR(1)).zzzz;
precise vec4 b = (fc[113]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x720: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (varying6).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x730: EX2
precise vec4 a = (readR(1)).yyyy;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x740: MAD
precise vec4 a = (-(readR(0)).xyzw);
precise vec4 b = (readR(1)).xxxx;
precise vec4 c = (readR(1)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x750: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[118]).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x770: MOV
precise vec4 a = (readR(1)).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x790: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[122]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
colour0 = readR(0);
colour1 = readR(2);
colour2 = readR(3);
colour3 = readR(4);
}
