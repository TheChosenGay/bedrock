#type vertex
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;

uniform mat4 u_Model;
uniform mat4 u_ViewProjection;
out vec4 vColor;
void main()
{
    gl_Position = u_ViewProjection * u_Model * vec4(aPos.x, aPos.y, aPos.z, 1.0);
    vColor = aColor;
}

#type fragment
#version 330 core
layout(location = 0) out vec4 color;
in vec4 vColor;
void main()
{
    color = vColor;
}
