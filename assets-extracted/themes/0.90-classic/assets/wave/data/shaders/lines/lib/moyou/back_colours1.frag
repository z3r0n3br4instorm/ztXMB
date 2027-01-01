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

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[79]; };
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
writeR(1, value, enabled);
}
{ // Original instruction at 0x10: MOV
precise vec4 a = (fc[2]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x30: ADD
precise vec4 a = (readR(1)).xxxy;
precise vec4 b = (fc[4]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x50: DP2
precise vec4 a = (readR(0)).zwzz;
precise vec4 b = (readR(0)).zwzz;
precise vec4 value = vec4(dot(a.xy, b.xy));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x60: MAD
precise vec4 a = (-(readR(1)).xyzw);
precise vec4 b = (fc[7]).xxxx;
precise vec4 c = (readR(1)).yyyy;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x80: COS
precise vec4 a = (fc[9]).xxxx;
precise vec4 value = (vec4(cos(a.x)) * 0.5);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xa0: ADD
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (fc[11]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xc0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[13]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xe0: MAD
precise vec4 a = (-(readR(1)).yyyy);
precise vec4 b = (fc[15]).xxxx;
precise vec4 c = (fc[15]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x100: MUL
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (readR(0)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x110: MAD
precise vec4 a = (-(readR(1)).yyyy);
precise vec4 b = (fc[18]).xxxx;
precise vec4 c = (fc[18]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x130: MUL
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (fc[20]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x150: MOV
precise vec4 a = (readR(0)).yyyy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x160: MUL
precise vec4 a = (-(readR(1)).wwww);
precise vec4 b = (fc[23]).xxxx;
precise vec4 value = ((a * b) * 0.5);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x180: DP2
precise vec4 a = (readR(0)).zwzz;
precise vec4 b = (readR(0)).xyzw;
precise vec4 value = vec4(dot(a.xy, b.xy));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x190: EX2
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1a0: MAD
precise vec4 a = (readR(1)).zzzz;
precise vec4 b = (fc[27]).xxxx;
precise vec4 c = (fc[27]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1c0: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[29]).xxxx;
precise vec4 value = ((a * b) * 8.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1e0: MOV
precise vec4 a = (readR(0)).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1f0: EX2
precise vec4 a = (-(readR(2)).yyyy);
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x200: MAD
precise vec4 a = (-(readR(1)).yyyy);
precise vec4 b = (fc[33]).xxxx;
precise vec4 c = (fc[33]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x220: DP2
precise vec4 a = (readR(0)).zwzz;
precise vec4 b = (fc[35]).yzzw;
precise vec4 value = vec4(dot(a.xy, b.xy));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x240: MUL
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (fc[37]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x270: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[40]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x290: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x2a0: EX2
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x2b0: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(0)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x2c0: ADD
precise vec4 a = (readR(2)).xxxx;
precise vec4 b = (fc[45]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2e0: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[47]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x300: EX2
precise vec4 a = (readR(1)).yyyy;
precise vec4 value = (vec4(exp2(a.x)) * 0.5);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x310: MUL
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (fc[50]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x330: MIN
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[52]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x350: MAX
precise vec4 a = (readR(2)).wwww;
precise vec4 b = (fc[54]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x370: EX2
precise vec4 a = (readR(3)).yyyy;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x380: MUL
precise vec4 a = (readR(2)).xxxx;
precise vec4 b = (fc[57]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x3a0: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(3)).wwww;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x3b0: EX2
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x3c0: ADD
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[61]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x3e0: MOV
precise vec4 a = (readR(0)).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x3f0: EX2
precise vec4 a = (readR(1)).xyzw;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x410: DP3
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[66]).xyzw;
precise vec4 value = vec4(dot(a.xyz, b.xyz));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x430: EX2
precise vec4 a = (readR(0)).yyyy;
precise vec4 value = (vec4(exp2(a.x)) * 0.25);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x440: MAD
precise vec4 a = (readR(0)).xxxx;
precise vec4 b = (fc[69]).xxxx;
precise vec4 c = (readR(3)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x460: RCP
precise vec4 a = (readR(3)).wwww;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x470: MAD
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (readR(2)).xyzw;
precise vec4 c = (-(readR(2)).xyzw);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x480: MAD
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (fc[73]).xxxx;
precise vec4 c = (readR(2)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x4a0: MAD
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (fc[75]).yyyy;
precise vec4 c = (fc[75]).yyyy;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x4c0: MOV
precise vec4 a = (fc[77]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x4e0: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(0)).xxxx;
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
