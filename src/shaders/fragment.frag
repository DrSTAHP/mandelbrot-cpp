#version 450

layout(location = 0) in vec2 inPos;

layout(set = 3, binding = 0) uniform UniformBufferObject {
    dvec2 ViewPos;
    vec2 Resolution;

    uint Iterations;
    double ZoomFactor;
} ubo;

layout(location = 0) out vec4 outColor;

vec3 palette(float t) {
    vec3 a = vec3(0.5, 0.5, 0.5);
    vec3 b = vec3(0.5, 0.5, 0.5);
    vec3 c = vec3(1.0, 1.0, 1.0);
    vec3 d = vec3(0.00, 0.33, 0.67);
    return a + b * cos(6.28318 * (c * t + d));
}

void main() {
    vec2 vecCenter = vec2(-0.5, 0.0);
    dvec2 vecViewPos = ubo.ViewPos + dvec2(vecCenter);

    float Aspect = (ubo.Resolution.x / ubo.Resolution.y);

    vec2 vecPos = vec2(inPos.x * Aspect, inPos.y);
    dvec2 vecCurrentImaginary = dvec2(vecViewPos) + (dvec2(vecPos) * ubo.ZoomFactor);

    uint iter;
    dvec2 z = dvec2(0.0, 0.0);
    float mag_sqrt;
    vec2 z32;
    for(iter = 0; iter < ubo.Iterations; ++iter)
    {
        z = dvec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + vecCurrentImaginary;
        z32 = vec2(z);
        mag_sqrt = dot(z32, z32);
        if(mag_sqrt > 4.0)
            break; 
    }

    if(iter == ubo.Iterations)
    {
        outColor = vec4(0.0, 0.0, 0.0, 1.0);
    }
    else
    {
        float color = float(iter) - log2(0.5 * log2(mag_sqrt));
        outColor = vec4(palette(color * 0.003), 1.0);
    }
}