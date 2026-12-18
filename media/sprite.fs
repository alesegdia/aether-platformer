#version 330 core
out vec4 FragColor;

in vec3 ourColor;
in vec2 TexCoord;

// texture samplers
uniform sampler2D texture1;

uniform float bias;

// Per-sprite color multiplier (ISpriteNode::SetColor), opaque white by default.
uniform vec4 tint;

void main()
{
    vec4 color = texture(texture1, TexCoord);
    if(color.a < 0.1)
        discard;
    FragColor = color * tint;
}
