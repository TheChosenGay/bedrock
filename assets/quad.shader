#type vertex
#version 330 core
// pos已经是变换到世界坐标系
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in float aTexSlot;

uniform mat4 u_ViewProjection;
out vec2 vTexCoord;
flat out float vTexSlot;
void main()
{
    gl_Position = u_ViewProjection * vec4(aPos.x, aPos.y, aPos.z, 1.0);
    vTexCoord = aTexCoord;
    vTexSlot = aTexSlot;
}

#type fragment
#version 330 core
layout(location = 0) out vec4 color;
uniform sampler2D u_Textures[16];
in vec2 vTexCoord;
flat in float vTexSlot;
void main()
{
    color = texture(u_Textures[int(vTexSlot)], vTexCoord);
}
