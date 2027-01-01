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

layout(std140, binding=1) uniform FragmentConstants { vec4 fc[538]; };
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
layout(binding=2) uniform sampler2D tex2;
layout(binding=3) uniform sampler2D tex3;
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
precise vec4 a = (fc[1]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x20: MOV
precise vec4 a = (varying3).xxxy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x30: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[4]).xxxy;
precise vec4 c = (fc[4]).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x50: FLR
precise vec4 a = (readR(0)).zwzz;
precise vec4 value = floor(a);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x60: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (-(readR(0)).xxxy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x70: MOV
precise vec4 a = (fc[8]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x90: MUL
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (fc[10]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0xb0: ADD
precise vec4 a = (readR(3)).yyyy;
precise vec4 b = (fc[12]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xe0: MUL
precise vec4 a = (readR(5)).xxxx;
precise vec4 b = (readR(0)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xf0: MUL
precise vec4 a = (readR(5)).zwzz;
precise vec4 b = (readR(5)).zwzz;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x100: COS
precise vec4 a = (readR(1)).zzzz;
precise vec4 value = vec4(cos(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x110: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(5)).zwzz;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x120: MAD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[19]).xxxx;
precise vec4 c = (fc[19]).yyyy;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x140: MAD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 c = (fc[21]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x160: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[23]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x180: MOV
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x190: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(2)).zwzz;
precise vec4 c = (readR(0)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1a0: SIN
precise vec4 a = (readR(1)).zzzz;
precise vec4 value = vec4(sin(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1b0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[28]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1d0: MOV
precise vec4 a = (fc[30]).yyyy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1f0: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[32]).xyxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x210: MAD
precise vec4 a = (-(readR(0)).zzzz);
precise vec4 b = (fc[34]).zzzz;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x230: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex0, textureCoordinate(0, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x240: MIN
precise vec4 a = (readR(1)).yyyy;
precise vec4 b = (readR(1)).zzzz;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x250: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(1)).zzzz;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x260: MUL
precise vec4 a = (readR(2)).wwww;
precise vec4 b = (readR(2)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x270: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[40]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x290: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[42]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2b0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[44]).xxxx;
precise vec4 c = (readR(3)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x2d0: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[46]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x2f0: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(5)).wwww;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x300: MAX
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (readR(5)).yyyy;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x310: MOV
precise vec4 a = (readR(2)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x320: SEQ
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(4)).xxxx;
precise vec4 value = vec4(equal(a, b));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
if (enabled[3]) cc[0][3] = value[3];
}
{ // Original instruction at 0x330: DP2
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(2)).zwzz;
precise vec4 value = vec4(dot(a.xy, b.xy));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x340: ADD
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (-(readR(4)).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x360: MUL
precise vec4 a = (readR(4)).yyyy;
precise vec4 b = (fc[55]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x380: ADD
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (-(readR(1)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x390: MOV
precise vec4 a = (fc[58]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x3b0: DIV
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(2)).wwww;
precise vec4 value = (a / b.x);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x3c0: SGT
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (readR(1)).xxyx;
precise vec4 value = clamp(vec4(greaterThan(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeH(4, value, enabled);
}
{ // Original instruction at 0x3d0: SLT
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (readR(1)).yxxx;
precise vec4 value = clamp(vec4(lessThan(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeH(4, value, enabled);
}
{ // Original instruction at 0x3e0: ADD
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (fc[63]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x400: ADD
precise vec4 a = (readR(5)).wwww;
precise vec4 b = (fc[65]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x420: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(readR(1)).yyyy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x430: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(5)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x440: ADD
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (-(readR(1)).zzzz);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x450: ADD
precise vec4 a = (readR(1)).yyyy;
precise vec4 b = (-(readR(1)).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x460: ADD
precise vec4 a = (readH(4)).zwzz;
precise vec4 b = (-(readH(4)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x480: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[73]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x4a0: SIN
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = vec4(sin(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x4b0: MAD
precise vec4 a = (-(readR(1)).xxxx);
precise vec4 b = (fc[76]).xxxx;
precise vec4 c = (readR(3)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x4d0: COS
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = vec4(cos(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x4e0: ADD
precise vec4 a = (readR(2)).wwww;
precise vec4 b = (fc[79]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x500: ADD
precise vec4 a = (-(readR(5)).xyzw);
precise vec4 b = (readR(5)).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x510: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x520: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[83]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x540: MAD
precise vec4 a = (-abs((readR(2)).xyzw));
precise vec4 b = (readR(1)).xyzw;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x550: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[86]).xxxx;
precise vec4 c = (readR(3)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x570: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (readR(2)).xyzw;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x580: MOV
precise vec4 a = (fc[89]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x5a0: ADD
precise vec4 a = (readR(2)).wwww;
precise vec4 b = (fc[91]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x5c0: MOV
precise vec4 a = (readR(1)).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x5d0: MOV
precise vec4 a = (readR(1)).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x5e0: DP2
precise vec4 a = (readR(2)).zwzz;
precise vec4 b = (readR(5)).xyzw;
precise vec4 value = vec4(dot(a.xy, b.xy));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x5f0: ADD
precise vec4 a = (-(readR(2)).xyzw);
precise vec4 b = (readR(5)).zzzz;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x600: MAD
precise vec4 a = (-abs((readR(2)).xyzw));
precise vec4 b = (readR(5)).xxxx;
precise vec4 c = (readR(5)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x610: MUL
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[98]).xxxx;
precise vec4 value = ((a * b) * 8.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x630: SLT
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (-(readR(2)).yyyy);
precise vec4 value = vec4(lessThan(a, b));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
if (enabled[0]) cc[0][0] = value[0];
}
{ // Original instruction at 0x640: ADD
precise vec4 a = (readR(2)).xxxx;
precise vec4 b = (readR(2)).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x650: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex1, textureCoordinate(1, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x660: MIN
precise vec4 a = (readR(1)).yyyy;
precise vec4 b = (readR(1)).zzzz;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x670: MOV
precise vec4 a = (readR(2)).zzzz;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x680: ADD
precise vec4 a = (readR(2)).zzzz;
precise vec4 b = (fc[105]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = notEqual(cc[0].xxxx, vec4(0.0));
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x6a0: MAX
precise vec4 a = (readR(1)).yyyy;
precise vec4 b = (readR(1)).xyzw;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x6b0: MIN
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (readR(6)).xyzw;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x6c0: MAX
precise vec4 a = (readR(1)).xxxx;
precise vec4 b = (readR(4)).xyzw;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x6d0: MOV
precise vec4 a = (readR(1)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x6e0: ADD
precise vec4 a = (readR(4)).zzzz;
precise vec4 b = (-(readR(1)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x6f0: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (-(readR(6)).wwww);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x700: SEQ
precise vec4 a = (readR(4)).zzzz;
precise vec4 b = (readR(6)).wwww;
precise vec4 value = vec4(equal(a, b));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
if (enabled[1]) cc[0][1] = value[1];
}
{ // Original instruction at 0x710: MUL
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (fc[114]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x730: DIV
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(5)).xyzw;
precise vec4 value = (a / b.x);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x740: SLT
precise vec4 a = (readR(4)).zzzz;
precise vec4 b = (readR(1)).yxxx;
precise vec4 value = clamp(vec4(lessThan(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeH(10, value, enabled);
}
{ // Original instruction at 0x750: SGT
precise vec4 a = (readR(4)).zzzz;
precise vec4 b = (readR(1)).xxyx;
precise vec4 value = clamp(vec4(greaterThan(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
writeH(10, value, enabled);
}
{ // Original instruction at 0x760: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[119]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x780: SGT
precise vec4 a = (readR(6)).xxxx;
precise vec4 b = (fc[121]).xxxx;
precise vec4 value = vec4(greaterThan(a, b));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
if (enabled[2]) cc[0][2] = value[2];
}
{ // Original instruction at 0x7a0: ADD
precise vec4 a = (readR(1)).yyyy;
precise vec4 b = (-(readR(1)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x7b0: ADD
precise vec4 a = (readR(2)).xxxx;
precise vec4 b = (fc[124]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x7d0: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(readR(1)).zzzz);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x7e0: ADD
precise vec4 a = (-(readR(2)).xyzw);
precise vec4 b = (readR(2)).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x7f0: ADD
precise vec4 a = (readH(10)).zwzz;
precise vec4 b = (-(readH(10)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x800: ADD
precise vec4 a = (readR(5)).zzzz;
precise vec4 b = (fc[129]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x820: MAD
precise vec4 a = (-abs((readR(2)).xyzw));
precise vec4 b = (readR(1)).xyzw;
precise vec4 c = (readR(1)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x830: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(1)).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x840: ADD
precise vec4 a = (readR(1)).zzzz;
precise vec4 b = (-(readR(1)).yyyy);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x850: ADD
precise vec4 a = (-(readR(6)).zzzz);
precise vec4 b = (readR(1)).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x860: MAD
precise vec4 a = (-abs((readR(2)).yyyy));
precise vec4 b = (readR(6)).yyyy;
precise vec4 c = (readR(6)).yyyy;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x870: MOV
precise vec4 a = (readR(6)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x880: SLT
precise vec4 a = (readR(6)).zzzz;
precise vec4 b = (-(readR(1)).zzzz);
precise vec4 value = vec4(lessThan(a, b));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
if (enabled[0]) cc[0][0] = value[0];
}
{ // Original instruction at 0x890: MOV
precise vec4 a = (readR(4)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x8a0: DIV
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(4)).wwww;
precise vec4 value = (a / b.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x8b0: MOV
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x8c0: ADD
precise vec4 a = (readR(6)).zzzz;
precise vec4 b = (readR(1)).zzzz;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x8d0: MOV
precise vec4 a = (readR(4)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x8e0: MOV
precise vec4 a = (varying3).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x8f0: ADD
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (fc[144]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = notEqual(cc[0].zzzz, vec4(0.0));
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x910: EX2
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x920: MOV
precise vec4 a = (fc[147]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x940: MOV
precise vec4 a = (readR(2)).xyzw;
precise vec4 value = a;
bvec4 enabled = notEqual(cc[0].wwww, vec4(0.0));
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x960: MOV
precise vec4 a = (readR(4)).zzzz;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x970: MOV
precise vec4 a = (readR(4)).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x980: ADD
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (fc[153]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = notEqual(cc[0].xxxx, vec4(0.0));
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x9a0: MOV
precise vec4 a = (fc[155]).yyyy;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x9c0: DIV
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (readR(4)).zzzz;
precise vec4 value = (a / b.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x9d0: SGT
precise vec4 a = (readR(2)).zzzz;
precise vec4 b = (fc[158]).xxxx;
precise vec4 value = vec4(greaterThan(a, b));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
if (enabled[3]) cc[0][3] = value[3];
}
{ // Original instruction at 0x9f0: MOV
precise vec4 a = (readR(2)).zzzz;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xa00: ADD
precise vec4 a = (readR(2)).zzzz;
precise vec4 b = (fc[161]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = notEqual(cc[0].wwww, vec4(0.0));
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xa20: MOV
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xa30: MOV
precise vec4 a = (readR(4)).xywz;
precise vec4 value = a;
bvec4 enabled = notEqual(cc[0].yyyy, vec4(0.0));
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xa40: ADD
precise vec4 a = (readR(5)).zzzz;
precise vec4 b = (fc[165]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0xa60: ADD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[167]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xa80: MOV
precise vec4 a = (fc[169]).yyyy;
precise vec4 value = clamp(a, -2.0, 2.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
if (enabled[0]) cc[0][0] = value[0];
}
{ // Original instruction at 0xaa0: MUL
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (readR(4)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xab0: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[172]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xad0: MUL
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (fc[174]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xaf0: EX2
precise vec4 a = (readR(3)).zzzz;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xb00: MAD
precise vec4 a = (-(readR(3)).xyzw);
precise vec4 b = (fc[177]).xxxx;
precise vec4 c = (readR(5)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xb20: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[179]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xb40: MAD
precise vec4 a = (-(readR(1)).xyzw);
precise vec4 b = (fc[181]).xxxx;
precise vec4 c = (readR(5)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xb60: ADD
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (fc[183]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xb80: ADD
precise vec4 a = (readR(5)).wwww;
precise vec4 b = (fc[185]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0xba0: MUL
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(4)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xbb0: DIV
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(3)).zzzz;
precise vec4 value = ((a / b.x) * 0.25);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xbc0: ADD
precise vec4 a = (readR(3)).yyyy;
precise vec4 b = (fc[189]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xbe0: MUL
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (readR(1)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xbf0: ADD
precise vec4 a = (readR(3)).yyyy;
precise vec4 b = (fc[192]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xc10: MUL
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (fc[194]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xc30: MUL
precise vec4 a = (readR(3)).xxxx;
precise vec4 b = (fc[196]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xc50: MIN
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (fc[198]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xc70: EX2
precise vec4 a = (readR(3)).yyyy;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xc80: ADD
precise vec4 a = (readR(5)).yyyy;
precise vec4 b = (fc[201]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xca0: ADD
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (fc[203]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xcc0: MUL
precise vec4 a = (readR(6)).yyyy;
precise vec4 b = (readR(6)).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xcd0: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[206]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xcf0: MAX
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (fc[208]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xd10: DIV
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (readR(3)).yyyy;
precise vec4 value = ((a / b.x) * 0.25);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xd20: MAD
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (readR(3)).wwww;
precise vec4 c = (readR(4)).xyzw;
precise vec4 value = (fma(a, b, c) * 4.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xd30: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 c = (readR(6)).xxxx;
precise vec4 value = (fma(a, b, c) * 4.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xd40: MOV
precise vec4 a = (varying3).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xd50: MOV
precise vec4 a = (readR(6)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xd60: MUL
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (fc[215]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xd80: MUL
precise vec4 a = (readR(6)).wwww;
precise vec4 b = (fc[217]).yyyy;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xda0: MIN
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (fc[219]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xdc0: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xdd0: MAX
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (fc[222]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xdf0: EX2
precise vec4 a = (readR(3)).yyyy;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xe00: MUL
precise vec4 a = (readR(6)).xxxx;
precise vec4 b = (fc[225]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xe20: MUL
precise vec4 a = (readR(5)).xxxx;
precise vec4 b = (fc[227]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xe40: MIN
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (fc[229]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xe60: EX2
precise vec4 a = (readR(3)).yyyy;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xe70: MAX
precise vec4 a = (readR(6)).xxxx;
precise vec4 b = (fc[232]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xe90: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xea0: ADD
precise vec4 a = (readR(3)).yyyy;
precise vec4 b = (fc[235]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0xec0: RCP
precise vec4 a = (readR(5)).wwww;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xed0: MUL
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[238]).xxxx;
precise vec4 value = ((a * b) * 4.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xef0: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(4)).xyzw;
precise vec4 c = (-(readR(4)).xyzw);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xf00: EX2
precise vec4 a = (-(readR(4)).xyzw);
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0xf10: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[242]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xf30: MUL
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (fc[244]).xxxx;
precise vec4 value = ((a * b) * 4.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xf50: EX2
precise vec4 a = (readR(3)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0xf60: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[247]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xf80: EX2
precise vec4 a = (-(readR(2)).wwww);
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xf90: MIN
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[250]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0xfb0: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[252]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xfd0: RCP
precise vec4 a = (readR(2)).wwww;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0xfe0: EX2
precise vec4 a = (-(readR(6)).xyzw);
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0xff0: MAD
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (readR(2)).wwww;
precise vec4 c = (-(readR(2)).wwww);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1000: ADD
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (fc[257]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1020: MAX
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[259]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1040: RCP
precise vec4 a = (readR(4)).yyyy;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1050: MAD
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (readR(3)).wwww;
precise vec4 c = (-(readR(3)).wwww);
precise vec4 value = (fma(a, b, c) * 0.25);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1060: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[263]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1080: MAD
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (readR(3)).xyzw;
precise vec4 c = (-(readR(3)).xyzw);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1090: EX2
precise vec4 a = (readR(4)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x10b0: DP2
precise vec4 a = (readR(6)).zwzz;
precise vec4 b = (fc[268]).xyxx;
precise vec4 value = vec4(dot(a.xy, b.xy));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x10d0: ADD
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (fc[270]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x10f0: RCP
precise vec4 a = (readR(3)).wwww;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1100: MAD
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (readR(5)).xyzw;
precise vec4 c = (-(readR(5)).xyzw);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1110: RCP
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1120: MUL
precise vec4 a = (readR(5)).xxxx;
precise vec4 b = (fc[275]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1140: MAD
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 c = (-(readR(3)).xyzw);
precise vec4 value = (fma(a, b, c) * 0.25);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1150: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[278]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1170: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[280]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1190: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[282]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x11b0: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[284]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x11d0: EX2
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x11e0: ADD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[287]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1200: MOV
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1210: MAD
precise vec4 a = (readR(5)).yyyy;
precise vec4 b = (readR(3)).zzzz;
precise vec4 c = (readR(3)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1220: MAD
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (readR(3)).xyzw;
precise vec4 c = (readR(3)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1230: RCP
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1240: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(0)).xyzw;
precise vec4 c = (-(readR(0)).xyzw);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1250: MUL
precise vec4 a = (readR(3)).xxxx;
precise vec4 b = (fc[294]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1270: MUL
precise vec4 a = (readR(2)).zzzz;
precise vec4 b = (fc[296]).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1290: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[298]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x12b0: MAD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(3)).xxxx;
precise vec4 c = (readR(3)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x12c0: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[301]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x12e0: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[303]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1300: MAD
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (readR(1)).zzzz;
precise vec4 c = (readR(1)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1310: EX2
precise vec4 a = (readR(0)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1320: MAD
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (readR(4)).wwww;
precise vec4 c = (readR(4)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1330: MAD
precise vec4 a = (readR(3)).wwww;
precise vec4 b = (readR(3)).xyzw;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1340: ADD
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (fc[309]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1360: RCP
precise vec4 a = (readR(4)).zzzz;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1370: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (readR(1)).zzzz;
precise vec4 c = (-(readR(1)).zzzz);
precise vec4 value = (fma(a, b, c) * 0.25);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1380: SGE
precise vec4 a = (fc[313]).xxxx;
precise vec4 b = (fc[313]).yyyy;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeH(3, value, enabled);
}
{ // Original instruction at 0x13a0: ADD
precise vec4 a = (readR(6)).wwww;
precise vec4 b = (fc[315]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x13c0: MAD
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(4)).zzzz;
precise vec4 c = (readR(4)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x13d0: MOV
precise vec4 a = (fc[318]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x13f0: ADD
precise vec4 a = (readR(4)).yyyy;
precise vec4 b = (fc[320]).yyyy;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1410: ADD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[322]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1430: MAD
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1440: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1450: MUL
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (fc[326]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1470: MAD
precise vec4 a = (-(readR(5)).yyyy);
precise vec4 b = (fc[328]).xxxx;
precise vec4 c = (fc[328]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1490: MAD
precise vec4 a = (-(readR(3)).xyzw);
precise vec4 b = (fc[330]).xxxx;
precise vec4 c = (fc[330]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x14b0: MUL
precise vec4 a = (readR(6)).yyyy;
precise vec4 b = (readR(3)).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x14c0: MUL
precise vec4 a = (readR(6)).yyyy;
precise vec4 b = (readR(3)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x14d0: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[334]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x14f0: SGE
precise vec4 a = (fc[336]).yyyy;
precise vec4 b = (fc[336]).zzzz;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeH(6, value, enabled);
}
{ // Original instruction at 0x1510: EX2
precise vec4 a = (readR(3)).zzzz;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1520: MAD
precise vec4 a = (-(readR(6)).wwww);
precise vec4 b = (fc[339]).xxxx;
precise vec4 c = (fc[339]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1540: MUL
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[341]).xxxx;
precise vec4 value = ((a * b) * 8.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1560: MUL
precise vec4 a = (readR(5)).wwww;
precise vec4 b = (readR(5)).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1570: EX2
precise vec4 a = (-(readR(6)).wwww);
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1580: SGE
precise vec4 a = (fc[345]).xxxx;
precise vec4 b = (fc[345]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0x15a0: DP2
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[347]).yzzw;
precise vec4 value = vec4(dot(a.xy, b.xy));
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x15c0: MAD
precise vec4 a = (-(readH(6)).yyyy);
precise vec4 b = (readH(1)).xxxx;
precise vec4 c = (readH(1)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x15d0: ADD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[350]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x15f0: MUL
precise vec4 a = (readR(6)).yyyy;
precise vec4 b = (readR(3)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1600: SGE
precise vec4 a = (fc[353]).xxxx;
precise vec4 b = (fc[353]).yyyy;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeH(6, value, enabled);
}
{ // Original instruction at 0x1620: SGE
precise vec4 a = (fc[355]).xxxx;
precise vec4 b = (fc[355]).yyyy;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeH(7, value, enabled);
}
{ // Original instruction at 0x1640: MUL
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (readR(4)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1650: SGE
precise vec4 a = (fc[358]).yyyy;
precise vec4 b = (fc[358]).zzzz;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(8, value, enabled);
}
{ // Original instruction at 0x1670: MAX
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[360]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1690: MAD
precise vec4 a = (-(readH(8)).xyzw);
precise vec4 b = (readH(6)).yyyy;
precise vec4 c = (readH(6)).yyyy;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x16a0: MAD
precise vec4 a = (-(readH(6)).xxxx);
precise vec4 b = (readH(8)).wwww;
precise vec4 c = (readH(8)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x16b0: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (fc[364]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x16d0: EX2
precise vec4 a = (readR(2)).zzzz;
precise vec4 value = (vec4(exp2(a.x)) * 0.25);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x16e0: SGE
precise vec4 a = (fc[367]).xxxx;
precise vec4 b = (fc[367]).yyyy;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(7, value, enabled);
}
{ // Original instruction at 0x1700: MOV
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1710: EX2
precise vec4 a = (readR(0)).zzzz;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1720: MUL
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (readR(5)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1730: MAD
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (readR(4)).xyzw;
precise vec4 c = (readR(3)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1740: MAD
precise vec4 a = (-(readH(7)).xyzw);
precise vec4 b = (readH(7)).wwww;
precise vec4 c = (readH(7)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1750: MAD
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (readR(4)).xyzw;
precise vec4 c = (readR(3)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1760: MAD
precise vec4 a = (-(readH(7)).xyzw);
precise vec4 b = (readH(3)).xxxx;
precise vec4 c = (readH(3)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1770: MAD
precise vec4 a = (-(readH(3)).xxxx);
precise vec4 b = (readH(6)).xxxx;
precise vec4 c = (readH(6)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1780: MAD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(3)).zzzz;
precise vec4 c = (readR(4)).yyyy;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1790: MAD
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (readR(3)).xyzw;
precise vec4 c = (readR(3)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x17a0: MOV
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x17b0: MAD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(4)).zzzz;
precise vec4 c = (readR(3)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = notEqual(cc[0].xxxx, vec4(0.0));
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x17c0: MUL
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (fc[381]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x17e0: MOV
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x17f0: EX2
precise vec4 a = (readR(3)).wwww;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1800: ADD
precise vec4 a = (-(readR(0)).xyzw);
precise vec4 b = (-(readR(2)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1810: ADD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (fc[386]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1830: ADD
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[388]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1850: ADD
precise vec4 a = (-(readR(3)).wwww);
precise vec4 b = (fc[390]).yyyy;
precise vec4 value = ((a + b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1870: ADD
precise vec4 a = (readR(2)).xxxx;
precise vec4 b = (fc[392]).xxxx;
precise vec4 value = clamp((a + b), 0.0, 1.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1890: MUL
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (fc[394]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x18b0: MUL
precise vec4 a = (readR(2)).yyyy;
precise vec4 b = (readR(5)).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x18c0: MOV
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x18d0: MUL
precise vec4 a = (readR(1)).zzzz;
precise vec4 b = (readR(5)).xyzw;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x18e0: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(1)).zzzz;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x18f0: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(6)).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1900: FRC
precise vec4 a = (readR(6)).wwww;
precise vec4 value = fract(a);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1910: MUL
precise vec4 a = (readR(6)).xxxx;
precise vec4 b = (readR(3)).zzzz;
precise vec4 value = ((a * b) * 0.5);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1920: SGE
precise vec4 a = (readR(6)).wwww;
precise vec4 b = (fc[403]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeH(8, value, enabled);
}
{ // Original instruction at 0x1940: MUL
precise vec4 a = (readR(2)).wwww;
precise vec4 b = (readR(4)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1950: SGE
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (fc[406]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(8, value, enabled);
}
{ // Original instruction at 0x1970: MUL
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(4)).zzzz;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1980: ADD
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (-(readR(4)).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1990: ADD
precise vec4 a = (readR(2)).xxxx;
precise vec4 b = (readR(4)).zzzz;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x19a0: MOV
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x19b0: ADD
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (-(readR(2)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x19c0: MOV
precise vec4 a = (readR(2)).xyzw;
precise vec4 value = clamp(a, -2.0, 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
if (enabled[3]) cc[0][3] = value[3];
}
{ // Original instruction at 0x19d0: SGE
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (fc[414]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(6, value, enabled);
}
{ // Original instruction at 0x19f0: SGE
precise vec4 a = (readR(6)).wwww;
precise vec4 b = (fc[416]).yyyy;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeH(6, value, enabled);
}
{ // Original instruction at 0x1a10: MOV
precise vec4 a = (readR(4)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1a20: SGE
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (fc[419]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(5, value, enabled);
}
{ // Original instruction at 0x1a40: MAD
precise vec4 a = (-(readH(8)).zzzz);
precise vec4 b = (readH(8)).xyzw;
precise vec4 c = (readH(8)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1a50: MAD
precise vec4 a = (-(readH(6)).wwww);
precise vec4 b = (readH(8)).xyzw;
precise vec4 c = (readH(8)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1a60: MOV
precise vec4 a = (readR(4)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1a70: MUL
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(5)).zzzz;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1a90: MOV
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1aa0: MAD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(5)).wwww;
precise vec4 c = (readR(6)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1ab0: MAD
precise vec4 a = (-(readH(6)).xyzw);
precise vec4 b = (readH(6)).wwww;
precise vec4 c = (readH(6)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1ac0: SGE
precise vec4 a = (readR(6)).wwww;
precise vec4 b = (fc[429]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeH(5, value, enabled);
}
{ // Original instruction at 0x1ae0: MAD
precise vec4 a = (-(readH(5)).zzzz);
precise vec4 b = (readH(6)).zzzz;
precise vec4 c = (readH(6)).zzzz;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1af0: MOV
precise vec4 a = (readR(6)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1b00: MAD
precise vec4 a = (readR(2)).zxyw;
precise vec4 b = (readR(0)).zzzz;
precise vec4 c = (readR(6)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1b10: MAD
precise vec4 a = (-(readH(5)).wwww);
precise vec4 b = (readH(5)).xyzw;
precise vec4 c = (readH(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1b20: MUL
precise vec4 a = (readR(5)).yyyy;
precise vec4 b = (readR(1)).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1b50: MOV
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1b60: MAD
precise vec4 a = (readR(4)).zxyw;
precise vec4 b = (readR(3)).yyyy;
precise vec4 c = (readR(6)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1b70: MOV
precise vec4 a = (readR(6)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1b80: MOV
precise vec4 a = (readR(6)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1b90: MAD
precise vec4 a = (readR(2)).yzxw;
precise vec4 b = (readR(0)).zzzz;
precise vec4 c = (readR(6)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1ba0: SGE
precise vec4 a = (readR(6)).xyzw;
precise vec4 b = (fc[443]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(4, value, enabled);
}
{ // Original instruction at 0x1bc0: MAD
precise vec4 a = (-(readH(4)).xyzw);
precise vec4 b = (readH(5)).xyzw;
precise vec4 c = (readH(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(6, value, enabled);
}
{ // Original instruction at 0x1bd0: MOV
precise vec4 a = (readR(4)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1be0: MAD
precise vec4 a = (readR(4)).yzxw;
precise vec4 b = (readR(6)).wwww;
precise vec4 c = (readR(6)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = notEqual(cc[0].wwww, vec4(0.0));
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1bf0: MUL
precise vec4 a = (readR(3)).zzzz;
precise vec4 b = (readR(5)).xyzw;
precise vec4 value = ((a * b) * 0.5);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1c00: MUL
precise vec4 a = (readR(3)).xyzw;
precise vec4 b = (readR(5)).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1c10: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (fc[450]).xxxx;
precise vec4 value = clamp((a + b), 0.0, 1.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1c30: MOV
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = clamp(a, -2.0, 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
if (enabled[3]) cc[0][3] = value[3];
}
{ // Original instruction at 0x1c40: MUL
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (fc[453]).xxxx;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1c60: FRC
precise vec4 a = (readR(0)).zzzz;
precise vec4 value = fract(a);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1c70: SGE
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[456]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeH(7, value, enabled);
}
{ // Original instruction at 0x1c90: SGE
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[458]).yyyy;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(7, value, enabled);
}
{ // Original instruction at 0x1cb0: MUL
precise vec4 a = (readR(4)).wwww;
precise vec4 b = (readR(5)).wwww;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1cc0: MAD
precise vec4 a = (-(readH(7)).xxxx);
precise vec4 b = (readH(7)).wwww;
precise vec4 c = (readH(7)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1cd0: MUL
precise vec4 a = (readR(5)).xyzw;
precise vec4 b = (readR(5)).yyyy;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1ce0: ADD
precise vec4 a = (readR(5)).wwww;
precise vec4 b = (-(readR(5)).xxxx);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1cf0: ADD
precise vec4 a = (readR(4)).xxxx;
precise vec4 b = (readR(4)).zzzz;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1d00: MOV
precise vec4 a = (readR(4)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1d10: SGE
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[466]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(6, value, enabled);
}
{ // Original instruction at 0x1d30: MOV
precise vec4 a = (readR(5)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1d40: ADD
precise vec4 a = (readR(5)).wwww;
precise vec4 b = (-(readR(4)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1d50: MOV
precise vec4 a = (readR(5)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1d60: MOV
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1d70: MUL
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (readR(5)).zzzz;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1d90: MAD
precise vec4 a = (-(readH(7)).xyzw);
precise vec4 b = (readH(6)).xyzw;
precise vec4 c = (readH(6)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1da0: MAD
precise vec4 a = (readR(4)).xyzw;
precise vec4 b = (readR(2)).wwww;
precise vec4 c = (readR(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1dc0: SGE
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[477]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(5, value, enabled);
}
{ // Original instruction at 0x1de0: MAD
precise vec4 a = (-(readH(5)).wwww);
precise vec4 b = (readH(7)).xxxx;
precise vec4 c = (readH(7)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1df0: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1e00: MAD
precise vec4 a = (readR(4)).zxyw;
precise vec4 b = (readR(3)).yyyy;
precise vec4 c = (readR(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1e20: SGE
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[483]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(6, value, enabled);
}
{ // Original instruction at 0x1e50: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1e60: MAD
precise vec4 a = (-(readH(6)).xyzw);
precise vec4 b = (readH(5)).xyzw;
precise vec4 c = (readH(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1e70: MOV
precise vec4 a = (readR(2)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1e80: MOV
precise vec4 a = (readR(5)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1e90: MAD
precise vec4 a = (readR(1)).zxyw;
precise vec4 b = (readR(2)).wwww;
precise vec4 c = (readR(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1ea0: SGE
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[491]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeH(5, value, enabled);
}
{ // Original instruction at 0x1ec0: SGE
precise vec4 a = (readR(0)).zzzz;
precise vec4 b = (fc[493]).xxxx;
precise vec4 value = clamp(vec4(greaterThanEqual(a, b)), -65504.0, 65504.0);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeH(1, value, enabled);
}
{ // Original instruction at 0x1ee0: MAD
precise vec4 a = (-(readH(5)).wwww);
precise vec4 b = (readH(6)).wwww;
precise vec4 c = (readH(6)).wwww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1ef0: MOV
precise vec4 a = (readR(3)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[2] = false;
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x1f00: MAD
precise vec4 a = (readR(4)).yzxw;
precise vec4 b = (readR(3)).yyyy;
precise vec4 c = (readR(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(5, value, enabled);
}
{ // Original instruction at 0x1f10: MOV
precise vec4 a = (readR(5)).wwww;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1f20: MAD
precise vec4 a = (-(readH(1)).xxxx);
precise vec4 b = (readH(5)).xyzw;
precise vec4 c = (readH(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1f30: MOV
precise vec4 a = (readR(2)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x1f40: MAD
precise vec4 a = (readR(1)).yzxw;
precise vec4 b = (readR(2)).wwww;
precise vec4 c = (readR(5)).xyzw;
precise vec4 value = fma(a, b, c);
bvec4 enabled = notEqual(cc[0].wwww, vec4(0.0));
enabled[3] = false;
writeR(4, value, enabled);
}
{ // Original instruction at 0x1f50: MOV
precise vec4 a = (varying3).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1f60: MAD
precise vec4 a = (-(readR(0)).xyzw);
precise vec4 b = (fc[503]).xxxx;
precise vec4 c = (readR(1)).yyyy;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1f80: MAD
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (fc[505]).yyyy;
precise vec4 c = (fc[505]).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[1] = false;
enabled[2] = false;
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x1fa0: MAD
precise vec4 a = (readR(0)).wwww;
precise vec4 b = (readR(1)).xxxx;
precise vec4 c = (readR(1)).xxxx;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1fb0: MIN
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[508]).xxxx;
precise vec4 value = min(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1fd0: MAX
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[510]).xxxx;
precise vec4 value = max(a, b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x1ff0: MUL
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[512]).xxxx;
precise vec4 value = ((a * b) * 2.0);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2010: MOV
precise vec4 a = (fc[514]).xxxx;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2030: MOV
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2040: EX2
precise vec4 a = (readR(0)).zzzz;
precise vec4 value = vec4(exp2(a.x));
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x2060: ADD
precise vec4 a = clamp((readR(2)).xyzw, 0.0, 1.0);
precise vec4 b = (-clamp((readR(4)).xyzw, 0.0, 1.0));
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x2070: ADD
precise vec4 a = (readR(2)).wwww;
precise vec4 b = (fc[520]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2090: RCP
precise vec4 a = (readR(0)).zzzz;
precise vec4 value = vec4(1.0 / a.x);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x20a0: MAD
precise vec4 a = (readR(2)).xyzw;
precise vec4 b = (readR(0)).zzzz;
precise vec4 c = (-(readR(0)).zzzz);
precise vec4 value = (fma(a, b, c) * 0.5);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x20b0: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex3, textureCoordinate(3, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(2, value, enabled);
}
{ // Original instruction at 0x20c0: TEX
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = texture(tex2, textureCoordinate(2, a.xy));
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x20d0: ADD
precise vec4 a = (-(readR(2)).xyzw);
precise vec4 b = (fc[526]).xxxx;
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x2100: MOV
precise vec4 a = (readR(0)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2110: MUL
precise vec4 a = clamp((readR(3)).xxxx, 0.0, 1.0);
precise vec4 b = (readR(0)).xxyz;
precise vec4 value = (a * b);
bvec4 enabled = bvec4(true);
enabled[0] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x2120: MAD
precise vec4 a = clamp((readR(3)).xxxx, 0.0, 1.0);
precise vec4 b = (readR(2)).xyzw;
precise vec4 c = (-(readR(3)).yzww);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2130: MAD
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (readR(1)).xyzw;
precise vec4 c = clamp((readR(4)).xyzw, 0.0, 1.0);
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x2150: MOV
precise vec4 a = (readR(1)).xyzw;
precise vec4 value = a;
bvec4 enabled = bvec4(true);
enabled[0] = false;
enabled[1] = false;
enabled[2] = false;
writeR(1, value, enabled);
}
{ // Original instruction at 0x2160: MAD
precise vec4 a = (readR(1)).wwww;
precise vec4 b = (readR(0)).xyzw;
precise vec4 c = (readR(3)).yzww;
precise vec4 value = fma(a, b, c);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(3, value, enabled);
}
{ // Original instruction at 0x2170: ADD
precise vec4 a = (readR(1)).xyzw;
precise vec4 b = (-(readR(3)).xyzw);
precise vec4 value = (a + b);
bvec4 enabled = bvec4(true);
enabled[3] = false;
writeR(0, value, enabled);
}
{ // Original instruction at 0x2180: MAD
precise vec4 a = (readR(0)).xyzw;
precise vec4 b = (fc[537]).xxxx;
precise vec4 c = (readR(3)).xyzw;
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
