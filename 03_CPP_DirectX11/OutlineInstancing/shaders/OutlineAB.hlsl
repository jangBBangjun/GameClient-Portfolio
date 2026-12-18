struct VertexInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float3 center : INSTANCE_CENTER;
    float3 size : INSTANCE_SIZE;
    float2 rotation : INSTANCE_ROTATION; // sin(yaw), cos(yaw)
    float4 color : INSTANCE_COLOR;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float3 normal : NORMAL;
    float3 world : TEXCOORD0;
    float4 color : COLOR;
};

float3 RotateYaw(float3 v, float2 rotation)
{
    return float3(rotation.y * v.x + rotation.x * v.z,
                  v.y,
                  -rotation.x * v.x + rotation.y * v.z);
}

VertexOutput TransformVertex(VertexInput input, float expansion)
{
    // The mesh has split face normals. The corner direction is shared
    // by adjacent faces so vertex expansion keeps the cube shell closed.
    const float3 offset = sign(input.position) * expansion;
    const float3 world = input.center +
        RotateYaw(input.position * input.size + offset, input.rotation);

    // Fixed orthographic camera. +Z in view space points away from the eye.
    const float3 forward = normalize(float3(0.28, -0.43, 1.0));
    const float3 right = normalize(cross(float3(0, 1, 0), forward));
    const float3 up = cross(forward, right);
    const float3 rel = world - float3(0, 1.25, 0);
    VertexOutput output;
    output.position = float4(dot(rel, right) / 9.60,
                             dot(rel, up) / 5.40,
                             (dot(rel, forward) + 20.0) / 40.0, 1.0);
    output.normal = RotateYaw(input.normal, input.rotation);
    output.world = world;
    output.color = input.color;
    return output;
}

VertexOutput VSMain(VertexInput input)
{
    return TransformVertex(input, 0.0);
}

VertexOutput VSOutline(VertexInput input)
{
    return TransformVertex(input, 0.065);
}

float4 PSMain(VertexOutput input) : SV_Target
{
    const float light = dot(normalize(input.normal), normalize(float3(-0.6, 0.9, -0.4)));
    const float band = light > 0.54 ? 1.0 : (light > 0.05 ? 0.78 : 0.53);
    float3 color = input.color.rgb * band;
    if (input.color.w < 0.5)
    {
        const float2 grid = abs(frac(input.world.xz + 0.5) - 0.5);
        const float gridLine = 1.0 - smoothstep(0.012, 0.03, min(grid.x, grid.y));
        color += gridLine * float3(0.045, 0.055, 0.058);
    }
    return float4(color, 1.0);
}

float4 PSOutline(VertexOutput input) : SV_Target
{
    return float4(0.012, 0.024, 0.031, 1.0);
}
