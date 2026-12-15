#version 330 core

out vec4 FragColor;

in vec3 ourColor;
in vec2 TexCoord;
in vec4 v_tileUvBounds;  // x=uvX0, y=uvY0, z=uvW, w=uvH
in float v_animWave;

// texture samplers
uniform sampler2D texture1;

uniform float bias;
uniform float u_time;
uniform int   u_waveMode;  // 0=scroll left, 1=sinusoidal wave, 2=staggered scroll

void main()
{
    vec2 uv = TexCoord;

    if (v_animWave > 0.5)
    {
        const float orthoSize    = 3.0;
        const float tileWidthPx  = 16.0;
        const float tileHeightPx = 16.0;
        // UV size of one texel (one game pixel)
        float texelUv = v_tileUvBounds.z / tileWidthPx;

        float shiftTexels;

        if (u_waveMode == 0)
        {
            // Scroll left: advance whole texels at a constant rate
            shiftTexels = floor(u_time * 8.0 / orthoSize);
        }
        else if (u_waveMode == 2)
        {
            // Scroll left with staggered rows: each row has a per-row time offset so
            // they start moving at slightly different times, but all at the same speed
            float localV2   = (TexCoord.y - v_tileUvBounds.y) / v_tileUvBounds.w;
            float rowIndex2 = floor(localV2 * tileHeightPx);
            float rowDelay  = rowIndex2 / tileHeightPx * 1.5;  // max delay in seconds across the tile
            float rowTime   = max(0.0, u_time - rowDelay);
            shiftTexels = floor(rowTime * 8.0 / orthoSize);
        }
        else
        {
            // Sinusoidal wave: each row oscillates back and forth with a per-row phase offset
            float localV   = (TexCoord.y - v_tileUvBounds.y) / v_tileUvBounds.w;
            float rowIndex = floor(localV * tileHeightPx);
            float rowPhase  = rowIndex / tileHeightPx * 6.28318;  // one full cycle across tile height
            float amplitude = 3.0;                                 // max texels of displacement
            float frequency = 2.0;                                 // oscillations per second
            shiftTexels = round(sin(u_time * frequency + rowPhase) * amplitude);
        }

        float uShift = shiftTexels * texelUv;
        // Wrap within the tile's own UV range so no bleed into adjacent tiles
        float newU = v_tileUvBounds.x + mod(TexCoord.x - v_tileUvBounds.x + uShift, v_tileUvBounds.z);
        uv = vec2(newU, TexCoord.y);
    }

    vec4 color = texture(texture1, uv);
    if(color.a < 0.1)
        discard;
    FragColor = color;
}
