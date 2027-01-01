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
{ // Original instruction at 0x0: ADD/NOP
precise vec4 a = (-(vc[463]).xyzw);
precise vec4 c = (attribute0).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a + c);
if (enabled.x) r[0].x = vectorValue.x;
if (enabled.y) r[0].y = vectorValue.y;
if (enabled.z) r[0].z = vectorValue.z;
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0x10: DP4/NOP
precise vec4 a = (attribute0).xyzw;
precise vec4 b = (vc[259]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.w) o[0].w = vectorValue.w;
}
{ // Original instruction at 0x20: DP4/NOP
precise vec4 a = (attribute0).xyzw;
precise vec4 b = (vc[258]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.z) o[0].z = vectorValue.z;
}
{ // Original instruction at 0x30: DP4/NOP
precise vec4 a = (attribute0).xyzw;
precise vec4 b = (vc[257]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.y) o[0].y = vectorValue.y;
}
{ // Original instruction at 0x40: DP3/NOP
precise vec4 a = (attribute9).xyzx;
precise vec4 b = (attribute9).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.x) r[2].x = vectorValue.x;
}
{ // Original instruction at 0x50: DP4/NOP
precise vec4 a = (attribute9).xyzw;
precise vec4 b = (attribute9).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x60: DP4/RSQ
precise vec4 a = (r[0]).xyzw;
precise vec4 b = (r[0]).xyzw;
precise vec4 c = (r[2]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.y) r[1].y = vectorValue.y;
if (enabled.y) r[2].y = scalarValue.y;
}
{ // Original instruction at 0x70: DP4/RSQ
precise vec4 a = (attribute0).xyzw;
precise vec4 b = (vc[256]).xyzw;
precise vec4 c = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.x) o[0].x = vectorValue.x;
if (enabled.x) r[1].x = scalarValue.x;
}
{ // Original instruction at 0x80: MOV/RSQ
precise vec4 a = (attribute8).xxxx;
precise vec4 c = (r[1]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.x) o[7].x = vectorValue.x;
if (enabled.x) r[2].x = scalarValue.x;
}
{ // Original instruction at 0x90: MUL/RCP
precise vec4 a = (r[1]).xxxx;
precise vec4 b = (attribute9).xyzw;
precise vec4 c = (r[2]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(1.0 / c.x);
if (enabled.x) r[1].x = vectorValue.x;
if (enabled.y) r[1].y = vectorValue.y;
if (enabled.z) r[1].z = vectorValue.z;
if (enabled.w) r[1].w = vectorValue.w;
if (enabled.y) r[2].y = scalarValue.y;
}
{ // Original instruction at 0xa0: MUL/NOP
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (r[0]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[0].x = vectorValue.x;
if (enabled.y) r[0].y = vectorValue.y;
if (enabled.z) r[0].z = vectorValue.z;
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0xb0: MUL/NOP
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (r[2]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[2].x = vectorValue.x;
}
{ // Original instruction at 0xc0: DP4/NOP
precise vec4 a = (r[1]).xyzw;
precise vec4 b = (r[0]).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a, b));
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0xd0: MUL/NOP
precise vec4 a = (r[2]).xxxx;
precise vec4 b = (vc[464]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0xe0: MOV/LG2
precise vec4 a = (r[1]).xxxx;
precise vec4 c = abs((r[0]).xxxx);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
precise vec4 scalarValue = vec4(log2(c.x));
if (enabled.y) o[7].y = vectorValue.y;
if (enabled.z) r[0].z = scalarValue.z;
}
{ // Original instruction at 0xf0: MUL/NOP
precise vec4 a = (attribute8).yyyy;
precise vec4 b = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.y) r[0].y = vectorValue.y;
}
{ // Original instruction at 0x100: MUL/NOP
precise vec4 a = (r[0]).zzzz;
precise vec4 b = (vc[466]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x110: MUL/EX2
precise vec4 a = abs((r[0]).xxxx);
precise vec4 b = (vc[465]).xxxx;
precise vec4 c = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
precise vec4 scalarValue = vec4(exp2(c.x));
if (enabled.z) r[0].z = vectorValue.z;
if (enabled.x) r[1].x = scalarValue.x;
}
{ // Original instruction at 0x120: MAD/NOP
precise vec4 a = abs((r[0]).xxxx);
precise vec4 b = (vc[462]).xxxx;
precise vec4 c = (-(vc[462]).yyyy);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
vectorValue = clamp(vectorValue, 0.0, 1.0);
if (enabled.x) r[0].x = vectorValue.x;
}
{ // Original instruction at 0x130: MUL/NOP
precise vec4 a = (r[1]).xxxx;
precise vec4 b = (vc[467]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0x140: MUL/NOP
precise vec4 a = (r[0]).wwww;
precise vec4 b = (r[0]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0x150: MUL/NOP
precise vec4 a = (r[0]).zwzz;
precise vec4 b = (r[0]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) o[8].x = vectorValue.x;
if (enabled.y) o[8].y = vectorValue.y;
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
