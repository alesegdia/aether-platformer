#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec4 aTileUvBounds;
layout (location = 3) in float aAnimWave;

out vec2 TexCoord;
out vec4 v_tileUvBounds;
out float v_animWave;

uniform mat4 model;
uniform mat4 viewProjection;

void main()
{
    gl_Position = viewProjection * model * vec4(aPos, 1.0);
    TexCoord = vec2(aTexCoord.x, aTexCoord.y);
    v_tileUvBounds = aTileUvBounds;
    v_animWave = aAnimWave;
}