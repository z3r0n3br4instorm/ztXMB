#version 430 core

layout(location=0) in vec4 attribute0;
layout(location=1) in vec4 attribute1;
layout(location=2) in vec4 attribute2;
layout(location=3) in vec4 attribute3;
layout(location=4) in vec4 attribute4;
layout(location=5) in vec4 attribute5;
layout(location=6) in vec4 attribute6;
layout(location=7) in vec4 attribute7;
layout(location=8) in vec4 attribute8;
layout(location=9) in vec4 attribute9;
layout(location=10) in vec4 attribute10;
layout(location=11) in vec4 attribute11;
layout(location=12) in vec4 attribute12;
layout(location=13) in vec4 attribute13;
layout(location=14) in vec4 attribute14;
layout(location=15) in vec4 attribute15;
layout(location=0) out vec4 varying0;
layout(location=1) out vec4 varying1;
layout(location=2) out vec4 varying2;
layout(location=3) out vec4 varying3;
layout(location=4) out vec4 varying4;
layout(location=5) out vec4 varying5;
layout(location=6) out vec4 varying6;
layout(location=7) out vec4 varying7;
layout(location=8) out vec4 varying8;
layout(location=9) out vec4 varying9;
layout(location=10) out vec4 varying10;
layout(location=11) out vec4 varying11;
layout(location=12) out vec4 varying12;

layout(std140, binding=0) uniform VertexConstants { vec4 vc[512]; };
void main() {
vec4 r[64]; vec4 o[16]; vec4 cc[2];
for (int i=0; i<64; ++i) r[i]=vec4(0.0);
for (int i=0; i<16; ++i) o[i]=vec4(0.0, 0.0, 0.0, 1.0);
cc[0]=vec4(0.0); cc[1]=vec4(0.0);
{ // Original instruction at 0x0: MOV/NOP
precise vec4 a = (vc[458]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) o[10].x = vectorValue.x;
if (enabled.y) o[10].y = vectorValue.y;
if (enabled.z) o[10].z = vectorValue.z;
}
{ // Original instruction at 0x10: MOV/NOP
precise vec4 a = (attribute0).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[0].x = vectorValue.x;
if (enabled.y) r[0].y = vectorValue.y;
if (enabled.z) r[0].z = vectorValue.z;
}
{ // Original instruction at 0x20: ADD/NOP
precise vec4 a = (-(vc[462]).xyzx);
precise vec4 c = (attribute0).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x30: ADD/NOP
precise vec4 a = (vc[461]).xyzx;
precise vec4 c = (-(attribute0).xyzx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[3].x = vectorValue.x;
if (enabled.y) r[3].y = vectorValue.y;
if (enabled.z) r[3].z = vectorValue.z;
}
{ // Original instruction at 0x40: MOV/NOP
precise vec4 a = (attribute8).xyxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) o[7].x = vectorValue.x;
if (enabled.y) o[7].y = vectorValue.y;
}
{ // Original instruction at 0x50: MOV/NOP
precise vec4 a = (vc[458]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.z) o[7].z = vectorValue.z;
if (enabled.w) o[7].w = vectorValue.w;
}
{ // Original instruction at 0x60: ADD/NOP
precise vec4 a = (-(vc[465]).zzzy);
precise vec4 c = (vc[465]).wwwx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.z) r[10].z = vectorValue.z;
if (enabled.w) r[10].w = vectorValue.w;
}
{ // Original instruction at 0x70: ADD/NOP
precise vec4 a = (-(vc[458]).wwww);
precise vec4 c = (attribute8).xyxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[10].x = vectorValue.x;
if (enabled.y) r[10].y = vectorValue.y;
}
{ // Original instruction at 0x80: MOV/NOP
precise vec4 a = (vc[458]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0x90: ADD/NOP
precise vec4 a = (-(vc[467]).xxxx);
precise vec4 c = (vc[467]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.w) r[4].w = vectorValue.w;
}
{ // Original instruction at 0xa0: MOV/NOP
precise vec4 a = (vc[458]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.w) r[2].w = vectorValue.w;
}
{ // Original instruction at 0xb0: MOV/NOP
precise vec4 a = (vc[458]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.w) r[1].w = vectorValue.w;
}
{ // Original instruction at 0xc0: DP4/NOP
precise vec4 a = (attribute11).xyzw;
precise vec4 b = (attribute11).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.w) r[3].w = vectorValue.w;
}
{ // Original instruction at 0xd0: MOV/NOP
precise vec4 a = (vc[465]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[5].x = vectorValue.x;
}
{ // Original instruction at 0xe0: MOV/NOP
precise vec4 a = (vc[458]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.w) r[8].w = vectorValue.w;
}
{ // Original instruction at 0xf0: MOV/NOP
precise vec4 a = (vc[264]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x100: MOV/NOP
precise vec4 a = (vc[265]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.y) r[1].y = vectorValue.y;
}
{ // Original instruction at 0x110: MOV/NOP
precise vec4 a = (vc[266]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x120: MOV/NOP
precise vec4 a = (vc[264]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[4].x = vectorValue.x;
}
{ // Original instruction at 0x130: MOV/NOP
precise vec4 a = (vc[265]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.y) r[4].y = vectorValue.y;
}
{ // Original instruction at 0x140: MOV/NOP
precise vec4 a = (vc[266]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.z) r[4].z = vectorValue.z;
}
{ // Original instruction at 0x150: ADD/NOP
precise vec4 a = (attribute0).xyzx;
precise vec4 c = (-(r[4]).xyzx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[4].x = vectorValue.x;
if (enabled.y) r[4].y = vectorValue.y;
if (enabled.z) r[4].z = vectorValue.z;
}
{ // Original instruction at 0x160: ADD/NOP
precise vec4 a = (-(attribute0).xyzx);
precise vec4 c = (r[1]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[6].x = vectorValue.x;
if (enabled.y) r[6].y = vectorValue.y;
if (enabled.z) r[6].z = vectorValue.z;
}
{ // Original instruction at 0x170: MUL/NOP
precise vec4 a = (r[8]).wwww;
precise vec4 b = (vc[463]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[1].x = vectorValue.x;
if (enabled.y) r[1].y = vectorValue.y;
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x180: ADD/NOP
precise vec4 a = (-(vc[457]).yxyy);
precise vec4 c = (r[5]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[11].x = vectorValue.x;
if (enabled.y) r[11].y = vectorValue.y;
}
{ // Original instruction at 0x190: ADD/NOP
precise vec4 a = (-(vc[455]).yyyy);
precise vec4 c = (r[5]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.w) r[6].w = vectorValue.w;
}
{ // Original instruction at 0x1a0: MIN/NOP
precise vec4 a = (r[2]).xyzx;
precise vec4 b = (r[3]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = min(a, b);
if (enabled.x) r[5].x = vectorValue.x;
if (enabled.y) r[5].y = vectorValue.y;
if (enabled.z) r[5].z = vectorValue.z;
}
{ // Original instruction at 0x1b0: MUL/NOP
precise vec4 a = (r[1]).xyzx;
precise vec4 b = (vc[463]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[3].x = vectorValue.x;
if (enabled.y) r[3].y = vectorValue.y;
if (enabled.z) r[3].z = vectorValue.z;
}
{ // Original instruction at 0x1c0: MUL/NOP
precise vec4 a = (r[1]).yzxy;
precise vec4 b = (vc[463]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x1d0: MUL/NOP
precise vec4 a = (r[1]).xyzx;
precise vec4 b = (vc[463]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[7].x = vectorValue.x;
if (enabled.y) r[7].y = vectorValue.y;
if (enabled.z) r[7].z = vectorValue.z;
}
{ // Original instruction at 0x1e0: ADD/NOP
precise vec4 a = (vc[465]).zzzz;
precise vec4 c = (-(r[11]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.w) r[7].w = vectorValue.w;
}
{ // Original instruction at 0x1f0: ADD/NOP
precise vec4 a = (r[2]).xyzx;
precise vec4 c = (-(r[7]).zxyz);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[1].x = vectorValue.x;
if (enabled.y) r[1].y = vectorValue.y;
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x200: ADD/NOP
precise vec4 a = (r[2]).yxzy;
precise vec4 c = (r[7]).xzyx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x210: MIN/NOP
precise vec4 a = (r[5]).xxxx;
precise vec4 b = (r[5]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = min(a, b);
if (enabled.x) r[5].x = vectorValue.x;
}
{ // Original instruction at 0x220: ADD/NOP
precise vec4 a = (-(r[3]).yxxy);
precise vec4 c = (-(r[3]).zzyz);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[3].x = vectorValue.x;
if (enabled.y) r[3].y = vectorValue.y;
if (enabled.z) r[3].z = vectorValue.z;
}
{ // Original instruction at 0x230: DP3/RSQ
precise vec4 a = (r[6]).xyzx;
precise vec4 b = (r[6]).xyzx;
precise vec4 c = (r[3]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.w) r[11].w = vectorValue.w;
if (enabled.y) r[5].y = scalarValue.y;
}
{ // Original instruction at 0x240: DP3/NOP
precise vec4 a = (r[4]).xyzx;
precise vec4 b = (r[4]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.x) r[12].x = vectorValue.x;
}
{ // Original instruction at 0x250: ADD/NOP
precise vec4 a = (r[11]).yyyy;
precise vec4 c = (-(r[6]).wwww);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.z) r[11].z = vectorValue.z;
}
{ // Original instruction at 0x260: ADD/NOP
precise vec4 a = (r[11]).xxxx;
precise vec4 c = (-(r[11]).yyyy);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.w) r[9].w = vectorValue.w;
}
{ // Original instruction at 0x270: MIN/NOP
precise vec4 a = (r[5]).xxxx;
precise vec4 b = (r[5]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = min(a, b);
if (enabled.w) r[3].w = vectorValue.w;
}
{ // Original instruction at 0x280: MUL/NOP
precise vec4 a = (r[5]).yyyy;
precise vec4 b = (attribute11).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[5].x = vectorValue.x;
if (enabled.y) r[5].y = vectorValue.y;
if (enabled.z) r[5].z = vectorValue.z;
if (enabled.w) r[5].w = vectorValue.w;
}
{ // Original instruction at 0x290: ADD/NOP
precise vec4 a = (vc[458]).yyyy;
precise vec4 c = (r[3]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[8].x = vectorValue.x;
if (enabled.y) r[8].y = vectorValue.y;
if (enabled.z) r[8].z = vectorValue.z;
}
{ // Original instruction at 0x2a0: MUL/NOP
precise vec4 a = (r[3]).wwww;
precise vec4 b = (vc[455]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
vectorValue = clamp(vectorValue, 0.0, 1.0);
if (enabled.z) r[7].z = vectorValue.z;
}
{ // Original instruction at 0x2b0: MOV/NOP
precise vec4 a = (r[2]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[7].x = vectorValue.x;
}
{ // Original instruction at 0x2c0: MOV/NOP
precise vec4 a = (r[1]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.y) r[7].y = vectorValue.y;
}
{ // Original instruction at 0x2d0: MOV/NOP
precise vec4 a = (r[1]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x2e0: MOV/NOP
precise vec4 a = (r[2]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x2f0: MUL/NOP
precise vec4 a = (r[5]).xyzx;
precise vec4 b = (vc[458]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[9].x = vectorValue.x;
if (enabled.y) r[9].y = vectorValue.y;
if (enabled.z) r[9].z = vectorValue.z;
}
{ // Original instruction at 0x300: MUL/NOP
precise vec4 a = (r[5]).wyzw;
precise vec4 b = (r[9]).xzxy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[3].x = vectorValue.x;
if (enabled.y) r[3].y = vectorValue.y;
if (enabled.z) r[3].z = vectorValue.z;
if (enabled.w) r[3].w = vectorValue.w;
}
{ // Original instruction at 0x310: MUL/NOP
precise vec4 a = (r[5]).xxxy;
precise vec4 b = (r[9]).xxxy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.z) r[5].z = vectorValue.z;
if (enabled.w) r[5].w = vectorValue.w;
}
{ // Original instruction at 0x320: MAD/NOP
precise vec4 a = (r[8]).wwww;
precise vec4 b = (-(r[7]).zzzz);
precise vec4 c = (vc[455]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.x) r[9].x = vectorValue.x;
}
{ // Original instruction at 0x330: MUL/NOP
precise vec4 a = (r[7]).zzzz;
precise vec4 b = (r[7]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.w) r[8].w = vectorValue.w;
}
{ // Original instruction at 0x340: MOV/NOP
precise vec4 a = (r[8]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.z) r[7].z = vectorValue.z;
}
{ // Original instruction at 0x350: MOV/NOP
precise vec4 a = (r[8]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[2].x = vectorValue.x;
}
{ // Original instruction at 0x360: MOV/NOP
precise vec4 a = (r[8]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.y) r[1].y = vectorValue.y;
}
{ // Original instruction at 0x370: ADD/NOP
precise vec4 a = (r[3]).zzzz;
precise vec4 c = (r[3]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[5].x = vectorValue.x;
}
{ // Original instruction at 0x380: ADD/NOP
precise vec4 a = (r[3]).yyyy;
precise vec4 c = (-(r[3]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.y) r[5].y = vectorValue.y;
}
{ // Original instruction at 0x390: MUL/RSQ
precise vec4 a = (r[10]).yyyy;
precise vec4 b = (r[1]).xyzw;
precise vec4 c = (r[12]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.x) r[1].x = vectorValue.x;
if (enabled.y) r[1].y = vectorValue.y;
if (enabled.z) r[1].z = vectorValue.z;
if (enabled.w) r[1].w = vectorValue.w;
if (enabled.w) r[3].w = scalarValue.w;
}
{ // Original instruction at 0x3a0: ADD/NOP
precise vec4 a = (-(r[5]).zzzz);
precise vec4 c = (-(r[5]).wwww);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.z) r[5].z = vectorValue.z;
}
{ // Original instruction at 0x3b0: MUL/NOP
precise vec4 a = (r[3]).wwww;
precise vec4 b = (-(r[4]).xyzx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[3].x = vectorValue.x;
if (enabled.y) r[3].y = vectorValue.y;
if (enabled.z) r[3].z = vectorValue.z;
}
{ // Original instruction at 0x3c0: MAD/NOP
precise vec4 a = (r[2]).xyzw;
precise vec4 b = (r[10]).xxxx;
precise vec4 c = (r[1]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.x) r[1].x = vectorValue.x;
if (enabled.y) r[1].y = vectorValue.y;
if (enabled.z) r[1].z = vectorValue.z;
if (enabled.w) r[1].w = vectorValue.w;
}
{ // Original instruction at 0x3d0: MUL/RSQ
precise vec4 a = (r[8]).wwww;
precise vec4 b = (r[9]).xxxx;
precise vec4 c = (r[11]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.w) r[2].w = vectorValue.w;
if (enabled.x) r[4].x = scalarValue.x;
}
{ // Original instruction at 0x3e0: DP3/RCP
precise vec4 a = (r[3]).xyzx;
precise vec4 b = (r[7]).xyzx;
precise vec4 c = (r[3]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.y) r[4].y = vectorValue.y;
if (enabled.x) r[2].x = scalarValue.x;
}
{ // Original instruction at 0x3f0: MAD/NOP
precise vec4 a = (r[4]).xxxx;
precise vec4 b = (r[6]).xyzx;
precise vec4 c = (r[3]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.x) r[3].x = vectorValue.x;
if (enabled.y) r[3].y = vectorValue.y;
if (enabled.z) r[3].z = vectorValue.z;
}
{ // Original instruction at 0x400: ADD/NOP
precise vec4 a = (vc[458]).yyyy;
precise vec4 c = (r[5]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.z) r[5].z = vectorValue.z;
}
{ // Original instruction at 0x410: ADD/NOP
precise vec4 a = (vc[458]).yyyy;
precise vec4 c = (-abs((r[4]).yyyy));
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.w) r[5].w = vectorValue.w;
}
{ // Original instruction at 0x420: MIN/NOP
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (r[11]).xyxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = min(a, b);
if (enabled.x) r[4].x = vectorValue.x;
if (enabled.y) r[4].y = vectorValue.y;
}
{ // Original instruction at 0x430: MIN/NOP
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (vc[465]).wyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = min(a, b);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x440: MOV/NOP
precise vec4 a = (r[5]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) o[11].x = vectorValue.x;
if (enabled.y) o[11].y = vectorValue.y;
if (enabled.z) o[11].z = vectorValue.z;
}
{ // Original instruction at 0x450: DP3/NOP
precise vec4 a = (r[5]).xyzx;
precise vec4 b = (vc[263]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.w) o[14].w = vectorValue.w;
}
{ // Original instruction at 0x460: DP3/NOP
precise vec4 a = (r[5]).xyzx;
precise vec4 b = (vc[262]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.z) o[14].z = vectorValue.z;
}
{ // Original instruction at 0x470: DP3/NOP
precise vec4 a = (r[5]).xyzx;
precise vec4 b = (vc[261]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.y) o[14].y = vectorValue.y;
}
{ // Original instruction at 0x480: DP3/NOP
precise vec4 a = (r[5]).xyzx;
precise vec4 b = (vc[260]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.x) o[14].x = vectorValue.x;
}
{ // Original instruction at 0x490: DP3/NOP
precise vec4 a = (r[3]).xyzx;
precise vec4 b = (r[3]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.x) r[6].x = vectorValue.x;
}
{ // Original instruction at 0x4a0: MAX/RCP
precise vec4 a = (r[2]).xyxx;
precise vec4 b = (vc[465]).zxzz;
precise vec4 c = (r[10]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = max(a, b);
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.y) r[6].y = scalarValue.y;
}
{ // Original instruction at 0x4b0: MAX/RCP
precise vec4 a = (r[4]).xxxx;
precise vec4 b = (r[11]).yyyy;
precise vec4 c = (r[10]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = max(a, b);
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.x) r[4].x = vectorValue.x;
if (enabled.z) r[6].z = scalarValue.z;
}
{ // Original instruction at 0x4c0: MAX/RCP
precise vec4 a = (r[2]).zzzz;
precise vec4 b = (r[11]).xxxx;
precise vec4 c = (r[9]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = max(a, b);
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.x) r[7].x = vectorValue.x;
if (enabled.z) r[4].z = scalarValue.z;
}
{ // Original instruction at 0x4d0: MAX/NOP
precise vec4 a = (r[4]).yyyy;
precise vec4 b = (r[6]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = max(a, b);
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x4e0: ADD/NOP
precise vec4 a = (r[2]).zzzz;
precise vec4 c = (-(r[6]).wwww);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x4f0: ADD/NOP
precise vec4 a = (r[7]).xxxx;
precise vec4 c = (-(r[11]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.y) r[4].y = vectorValue.y;
}
{ // Original instruction at 0x500: ADD/NOP
precise vec4 a = (r[4]).xxxx;
precise vec4 c = (-(r[11]).yyyy);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[4].x = vectorValue.x;
}
{ // Original instruction at 0x510: ADD/NOP
precise vec4 a = (-(vc[465]).zyzz);
precise vec4 c = (r[2]).xyxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
}
{ // Original instruction at 0x520: MUL/RCP
precise vec4 a = (r[4]).xxxx;
precise vec4 b = (r[4]).zzzz;
precise vec4 c = (r[7]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.z) r[4].z = vectorValue.z;
if (enabled.w) r[6].w = scalarValue.w;
}
{ // Original instruction at 0x530: MUL/LG2
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (r[6]).zzzz;
precise vec4 c = (r[5]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(log2(c.x));
if (enabled.z) r[6].z = vectorValue.z;
if (enabled.x) r[4].x = scalarValue.x;
}
{ // Original instruction at 0x540: MUL/RCP
precise vec4 a = (r[4]).yyyy;
precise vec4 b = (r[6]).wwww;
precise vec4 c = (r[11]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.y) r[4].y = vectorValue.y;
if (enabled.x) r[2].x = scalarValue.x;
}
{ // Original instruction at 0x550: MUL/RSQ
precise vec4 a = (r[4]).xxxx;
precise vec4 b = (vc[466]).xxxx;
precise vec4 c = (r[6]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.x) r[4].x = vectorValue.x;
if (enabled.x) r[6].x = scalarValue.x;
}
{ // Original instruction at 0x560: MAD/NOP
precise vec4 a = (-(r[2]).zzzz);
precise vec4 b = (r[2]).xxxx;
precise vec4 c = (r[4]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.y) r[4].y = vectorValue.y;
}
{ // Original instruction at 0x570: MUL/EX2
precise vec4 a = (r[2]).yyyy;
precise vec4 b = (r[6]).yyyy;
precise vec4 c = (r[4]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(exp2(c.x));
if (enabled.w) r[5].w = vectorValue.w;
if (enabled.x) r[4].x = scalarValue.x;
}
{ // Original instruction at 0x580: MUL/LG2
precise vec4 a = (r[6]).xxxx;
precise vec4 b = (r[3]).xyzx;
precise vec4 c = (r[5]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(log2(c.x));
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.z) r[2].z = vectorValue.z;
if (enabled.x) r[7].x = scalarValue.x;
}
{ // Original instruction at 0x590: DP3/LG2
precise vec4 a = (r[5]).xyzx;
precise vec4 b = (r[2]).xyzx;
precise vec4 c = (r[6]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
precise vec4 scalarValue = vec4(log2(c.x));
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.x) r[3].x = scalarValue.x;
}
{ // Original instruction at 0x5a0: ADD/NOP
precise vec4 a = (vc[458]).yyyy;
precise vec4 c = (-(r[4]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.y) r[2].y = vectorValue.y;
}
{ // Original instruction at 0x5b0: ADD/NOP
precise vec4 a = (vc[458]).yyyy;
precise vec4 c = (r[4]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x5c0: MUL/NOP
precise vec4 a = (r[3]).xxxx;
precise vec4 b = (vc[464]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[3].x = vectorValue.x;
}
{ // Original instruction at 0x5d0: MUL/NOP
precise vec4 a = (r[7]).xxxx;
precise vec4 b = (vc[464]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.y) r[3].y = vectorValue.y;
}
{ // Original instruction at 0x5e0: MUL/LG2
precise vec4 a = (r[2]).yyyy;
precise vec4 b = (vc[466]).yyyy;
precise vec4 c = abs((r[2]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(log2(c.x));
if (enabled.x) r[5].x = vectorValue.x;
if (enabled.z) r[3].z = scalarValue.z;
}
{ // Original instruction at 0x5f0: MUL/EX2
precise vec4 a = (attribute0).wwww;
precise vec4 b = (r[5]).xxxx;
precise vec4 c = (r[3]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(exp2(c.x));
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.x) r[4].x = scalarValue.x;
}
{ // Original instruction at 0x600: MUL/EX2
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (r[2]).zzzz;
precise vec4 c = (r[3]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(exp2(c.x));
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.x) r[3].x = scalarValue.x;
}
{ // Original instruction at 0x610: MUL/NOP
precise vec4 a = (r[3]).zzzz;
precise vec4 b = (vc[267]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.y) r[2].y = vectorValue.y;
}
{ // Original instruction at 0x620: MAD/NOP
precise vec4 a = (r[4]).xxxx;
precise vec4 b = (r[4]).wwww;
precise vec4 c = (vc[467]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x630: ADD/NOP
precise vec4 a = (vc[467]).zzzz;
precise vec4 c = (-(r[2]).zzzz);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.y) r[3].y = vectorValue.y;
}
{ // Original instruction at 0x640: MOV/EX2
precise vec4 a = (r[3]).xxxx;
precise vec4 c = (r[2]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
precise vec4 scalarValue = vec4(exp2(c.x));
if (enabled.y) r[4].y = vectorValue.y;
if (enabled.y) r[2].y = scalarValue.y;
}
{ // Original instruction at 0x650: MAD/NOP
precise vec4 a = (r[3]).xxxx;
precise vec4 b = (r[3]).yyyy;
precise vec4 c = (r[2]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x660: MUL/NOP
precise vec4 a = (r[2]).yyyy;
precise vec4 b = (vc[459]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.y) r[2].y = vectorValue.y;
}
{ // Original instruction at 0x670: MUL/NOP
precise vec4 a = (r[2]).zzzz;
precise vec4 b = (r[2]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[3].x = vectorValue.x;
}
{ // Original instruction at 0x680: MUL/NOP
precise vec4 a = (r[3]).wwww;
precise vec4 b = (r[2]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.y) r[2].y = vectorValue.y;
}
{ // Original instruction at 0x690: MAD/NOP
precise vec4 a = (r[1]).xyzw;
precise vec4 b = (r[3]).xxxx;
precise vec4 c = (r[0]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.x) r[0].x = vectorValue.x;
if (enabled.y) r[0].y = vectorValue.y;
if (enabled.z) r[0].z = vectorValue.z;
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0x6a0: MAX/NOP
precise vec4 a = abs((r[2]).yyyy);
precise vec4 b = (vc[458]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = max(a, b);
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x6b0: MOV/NOP
precise vec4 a = (r[2]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.y) cc[0].y = vectorValue.y;
}
{ // Original instruction at 0x6c0: NOP/RCP
precise vec4 c = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.y) r[1].y = scalarValue.y;
}
{ // Original instruction at 0x6d0: MIN/NOP
precise vec4 a = abs((r[2]).yyyy);
precise vec4 b = (vc[458]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = min(a, b);
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x6e0: MUL/NOP
precise vec4 a = (r[1]).xxxx;
precise vec4 b = (r[1]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x6f0: MUL/NOP
precise vec4 a = (r[1]).xxxx;
precise vec4 b = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.y) r[1].y = vectorValue.y;
}
{ // Original instruction at 0x700: MAD/NOP
precise vec4 a = (r[1]).yyyy;
precise vec4 b = (vc[457]).zzzz;
precise vec4 c = (vc[457]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x710: SGT/NOP
precise vec4 a = abs((r[2]).yyyy);
precise vec4 b = (vc[458]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(greaterThan(a, b));
if (enabled.x) cc[0].x = vectorValue.x;
}
{ // Original instruction at 0x720: MAD/NOP
precise vec4 a = (r[1]).zzzz;
precise vec4 b = (r[1]).yyyy;
precise vec4 c = (-(vc[456]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x730: DP4/NOP
precise vec4 a = (r[0]).xyzw;
precise vec4 b = (vc[259]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.w) o[0].w = vectorValue.w;
}
{ // Original instruction at 0x740: MAD/NOP
precise vec4 a = (r[1]).zzzz;
precise vec4 b = (r[1]).yyyy;
precise vec4 c = (vc[456]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x750: DP4/NOP
precise vec4 a = (r[0]).xyzw;
precise vec4 b = (vc[258]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.z) o[0].z = vectorValue.z;
}
{ // Original instruction at 0x760: MAD/NOP
precise vec4 a = (r[1]).zzzz;
precise vec4 b = (r[1]).yyyy;
precise vec4 c = (-(vc[456]).zzzz);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x770: DP4/NOP
precise vec4 a = (r[0]).xyzw;
precise vec4 b = (vc[257]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.y) o[0].y = vectorValue.y;
}
{ // Original instruction at 0x780: MAD/NOP
precise vec4 a = (r[1]).zzzz;
precise vec4 b = (r[1]).yyyy;
precise vec4 c = (vc[456]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.y) r[1].y = vectorValue.y;
}
{ // Original instruction at 0x790: DP4/NOP
precise vec4 a = (r[0]).xyzw;
precise vec4 b = (vc[256]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.x) o[0].x = vectorValue.x;
}
{ // Original instruction at 0x7a0: MUL/NOP
precise vec4 a = (r[1]).yyyy;
precise vec4 b = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.y) r[1].y = vectorValue.y;
}
{ // Original instruction at 0x7b0: MOV/NOP
precise vec4 a = (r[1]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x7c0: ADD/NOP
precise vec4 a = (vc[455]).xxxx;
precise vec4 c = (-(r[1]).yyyy);
bvec4 enabled = notEqual(cc[0].xyzw, vec4(0.0));
precise vec4 vectorValue = (a + c);
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x7d0: MOV/RCP
precise vec4 a = (r[0]).xyzw;
precise vec4 c = (vc[464]).zzzz;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.x) o[12].x = vectorValue.x;
if (enabled.y) o[12].y = vectorValue.y;
if (enabled.z) o[12].z = vectorValue.z;
if (enabled.w) o[12].w = vectorValue.w;
if (enabled.y) r[1].y = scalarValue.y;
}
{ // Original instruction at 0x7e0: MOV/NOP
precise vec4 a = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x7f0: MOV/NOP
precise vec4 a = (-(r[1]).xxxx);
bvec4 enabled = lessThan(cc[0].yyyy, vec4(0.0));
precise vec4 vectorValue = a;
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x800: MUL/NOP
precise vec4 a = (r[0]).xxxx;
precise vec4 b = (r[1]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x810: MUL/NOP
precise vec4 a = (r[0]).xxxx;
precise vec4 b = (vc[458]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x820: MOV/NOP
precise vec4 a = (r[0]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.w) r[4].w = vectorValue.w;
}
{ // Original instruction at 0x830: MUL/NOP
precise vec4 a = (r[0]).xxxx;
precise vec4 b = (vc[460]).yxyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[0].x = vectorValue.x;
if (enabled.y) r[0].y = vectorValue.y;
}
{ // Original instruction at 0x840: MOV/NOP
precise vec4 a = (r[4]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) o[9].x = vectorValue.x;
if (enabled.y) o[9].y = vectorValue.y;
if (enabled.z) o[9].z = vectorValue.z;
if (enabled.w) o[9].w = vectorValue.w;
}
{ // Original instruction at 0x850: MUL/NOP
precise vec4 a = (r[5]).wwww;
precise vec4 b = (r[0]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
vectorValue = clamp(vectorValue, 0.0, 1.0);
if (enabled.y) r[0].y = vectorValue.y;
}
{ // Original instruction at 0x860: MUL/NOP
precise vec4 a = (r[6]).zzzz;
precise vec4 b = (r[0]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
vectorValue = clamp(vectorValue, 0.0, 1.0);
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x870: ADD/NOP
precise vec4 a = (vc[458]).yyyy;
precise vec4 c = (-(r[0]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x880: ADD/NOP
precise vec4 a = (vc[458]).yyyy;
precise vec4 c = (-(r[0]).yyyy);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.y) r[0].y = vectorValue.y;
}
{ // Original instruction at 0x890: MUL/NOP
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (r[0]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x8a0: MUL/NOP
precise vec4 a = (r[0]).xxxx;
precise vec4 b = (r[0]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x8b0: MUL/NOP
precise vec4 a = (r[0]).xxxx;
precise vec4 b = (r[2]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.w) o[10].w = vectorValue.w;
}
gl_Position=o[0];
varying0=o[1]; varying1=o[2]; varying2=o[5];
varying3=o[7];
varying4=o[8];
varying5=o[9];
varying6=o[10];
varying7=o[11];
varying8=o[12];
varying9=o[13];
varying10=o[14];
varying11=o[15]; varying12=o[6];
}
