#version 330 core
out vec4 FragColor;

in vec3 ourColor;
in vec2 TexCoord;

// texture samplers
uniform sampler2D texture1;
uniform vec4 textColor;

uniform float bias;

// outline (outlineWidth in atlas pixels, 0 = disabled)
uniform vec4 outlineColor;
uniform float outlineWidth;
uniform vec2 texelSize;

const float TAU = 6.28318530718;
const int OUTLINE_SAMPLES = 16;

void main()
{
    vec4 color = texture(texture1, TexCoord);

    if (outlineWidth <= 0.0)
    {
        if(color.a < 0.1)
            discard;

        FragColor = color * textColor;
        return;
    }

    // strongest neighbour coverage on two rings (full and half radius) to avoid gaps
    float neighbour = 0.0;
    for (int i = 0; i < OUTLINE_SAMPLES; ++i)
    {
        float angle = TAU * float(i) / float(OUTLINE_SAMPLES);
        vec2 dir = vec2(cos(angle), sin(angle)) * texelSize;
        neighbour = max(neighbour, texture(texture1, TexCoord + dir * outlineWidth).a);
        neighbour = max(neighbour, texture(texture1, TexCoord + dir * outlineWidth * 0.5).a);
    }

    float fillA = color.a * textColor.a;
    float outA = neighbour * outlineColor.a;

    // fill over outline
    float alpha = fillA + outA * (1.0 - fillA);
    if (alpha < 0.1)
        discard;

    vec3 rgb = (textColor.rgb * fillA + outlineColor.rgb * outA * (1.0 - fillA)) / alpha;
    FragColor = vec4(rgb, alpha);
}
