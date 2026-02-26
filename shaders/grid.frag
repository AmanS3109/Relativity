#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec3 Color;
in vec2 TexCoord;
in float Depth;

out vec4 FragColor;

uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;
uniform float gridLineWidth;  // Width of grid lines (0.01 - 0.05)
uniform float gridSpacing;    // Spacing between grid lines (normalized, 0-1)

void main() {
    // Create grid pattern using texture coordinates
    float lineX = abs(fract(TexCoord.x / gridSpacing + 0.5) - 0.5);
    float lineZ = abs(fract(TexCoord.y / gridSpacing + 0.5) - 0.5);
    float line = min(lineX, lineZ);

    // Anti-aliased grid lines
    float gridFactor = 1.0 - smoothstep(0.0, gridLineWidth, line);

    // Curvature-based coloring
    float depthNorm = clamp(abs(Depth) / 5.0, 0.0, 1.0);

    // Base color: deep blue → purple → orange based on curvature depth
    vec3 shallowColor = vec3(0.05, 0.15, 0.4);   // Deep blue (flat space)
    vec3 midColor     = vec3(0.4, 0.1, 0.6);      // Purple (moderate curvature)
    vec3 deepColor    = vec3(0.9, 0.3, 0.1);       // Orange (extreme curvature)

    vec3 baseColor;
    if (depthNorm < 0.5) {
        baseColor = mix(shallowColor, midColor, depthNorm * 2.0);
    } else {
        baseColor = mix(midColor, deepColor, (depthNorm - 0.5) * 2.0);
    }

    // Grid line color (brighter than surface)
    vec3 gridColor = baseColor * 1.5 + vec3(0.2);

    // Simple lighting
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0) * 0.6 + 0.4;

    // Combine surface and grid
    vec3 surfaceColor = mix(baseColor * 0.3, gridColor, gridFactor);
    vec3 result = surfaceColor * diff * lightColor;

    // Slight transparency for the grid surface
    float alpha = 0.7 + 0.3 * gridFactor;

    FragColor = vec4(result, alpha);
}
