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
precise vec4 a = (attribute0).xyzw;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) o[0].x = vectorValue.x;
if (enabled.y) o[0].y = vectorValue.y;
if (enabled.z) o[0].z = vectorValue.z;
if (enabled.w) o[0].w = vectorValue.w;
}
{ // Original instruction at 0x10: MOV/NOP
precise vec4 a = (attribute8).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.w) o[8].w = vectorValue.w;
}
{ // Original instruction at 0x20: MOV/NOP
precise vec4 a = (attribute8).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) o[7].x = vectorValue.x;
}
{ // Original instruction at 0x30: DP3/NOP
precise vec4 a = (attribute9).xyzx;
precise vec4 b = (attribute9).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.x) r[1].x = vectorValue.x;
}
{ // Original instruction at 0x40: DP3/NOP
precise vec4 a = (attribute0).xyzx;
precise vec4 b = (attribute0).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.y) r[1].y = vectorValue.y;
}
{ // Original instruction at 0x50: MOV/RSQ
precise vec4 a = (vc[466]).xxxx;
precise vec4 c = (r[1]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.y) r[0].y = vectorValue.y;
if (enabled.x) r[1].x = scalarValue.x;
}
{ // Original instruction at 0x60: MOV/RSQ
precise vec4 a = (vc[467]).xxxx;
precise vec4 c = (r[1]).yyyy;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
precise vec4 scalarValue = vec4(inversesqrt(abs(c.x)));
if (enabled.x) r[0].x = vectorValue.x;
if (enabled.w) r[1].w = scalarValue.w;
}
{ // Original instruction at 0x70: MUL/NOP
precise vec4 a = (r[1]).xxxx;
precise vec4 b = (attribute9).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0x80: MUL/NOP
precise vec4 a = (r[1]).wwww;
precise vec4 b = (attribute0).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[1].x = vectorValue.x;
if (enabled.y) r[1].y = vectorValue.y;
if (enabled.z) r[1].z = vectorValue.z;
}
{ // Original instruction at 0x90: DP3/NOP
precise vec4 a = (r[1]).xyzx;
precise vec4 b = (r[2]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.z) r[0].z = vectorValue.z;
}
{ // Original instruction at 0xa0: DP3/NOP
precise vec4 a = (r[1]).xyzx;
precise vec4 b = (attribute9).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = vec4(dot(a.xyz, b.xyz));
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0xb0: MOV/NOP
precise vec4 a = (r[1]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.x) o[9].x = vectorValue.x;
if (enabled.y) o[9].y = vectorValue.y;
if (enabled.z) o[9].z = vectorValue.z;
}
{ // Original instruction at 0xc0: MUL/NOP
precise vec4 a = (r[1]).wwww;
precise vec4 b = abs((r[0]).wwww);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0xd0: MUL/NOP
precise vec4 a = (r[0]).zzzz;
precise vec4 b = (r[2]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) r[2].x = vectorValue.x;
if (enabled.y) r[2].y = vectorValue.y;
if (enabled.z) r[2].z = vectorValue.z;
}
{ // Original instruction at 0xe0: MOV/NOP
precise vec4 a = abs((r[0]).zzzz);
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.z) r[0].z = vectorValue.z;
}
{ // Original instruction at 0xf0: MAD/NOP
precise vec4 a = (-(r[2]).xyzx);
precise vec4 b = (vc[464]).xxxx;
precise vec4 c = (r[1]).xyzx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = fma(a, b, c);
if (enabled.x) o[10].x = vectorValue.x;
if (enabled.y) o[10].y = vectorValue.y;
if (enabled.z) o[10].z = vectorValue.z;
}
{ // Original instruction at 0x100: MUL/NOP
precise vec4 a = (r[0]).wwww;
precise vec4 b = (vc[465]).xxxx;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.w) r[0].w = vectorValue.w;
}
{ // Original instruction at 0x110: MUL/NOP
precise vec4 a = (r[0]).xyzx;
precise vec4 b = (r[0]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = (a * b);
if (enabled.x) o[8].x = vectorValue.x;
if (enabled.y) o[8].y = vectorValue.y;
if (enabled.z) o[8].z = vectorValue.z;
}
{ // Original instruction at 0x120: MOV/NOP
precise vec4 a = (r[0]).wwww;
bvec4 enabled = bvec4(true);
precise vec4 vectorValue = a;
if (enabled.y) o[7].y = vectorValue.y;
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
