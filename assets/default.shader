#type vertex
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 u_Model;
uniform mat4 u_ViewProjection;
out vec4 vColor;
out vec2 vTexCoord;
void main()
{
    gl_Position = u_ViewProjection * u_Model * vec4(aPos.x, aPos.y, aPos.z, 1.0);
    vColor = aColor;
    vTexCoord = aTexCoord;
}

#type fragment
#version 330 core
layout(location = 0) out vec4 color;
uniform sampler2D u_Texture;
in vec4 vColor;
in vec2 vTexCoord;
void main()
{
    color = texture(u_Texture, vTexCoord);
}
