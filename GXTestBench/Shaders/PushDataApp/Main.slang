struct VertexOutput
{
	float4 position : SV_POSITION;
	float3 color : COLOR;
	float2 uv : TEXCOORD0;
};

// shift is in radians (0 to 2 * PI, or use degrees * 0.01745329)
float3 HueShiftFast(float3 color, float shift)
{
    const float3 k = float3(0.57735, 0.57735, 0.57735); // 1.0 / sqrt(3.0)
    float cosAngle = cos(shift);
    return float3(
        color * cosAngle +
        cross(k, color) * sin(shift) +
        k * dot(k, color) * (1.0 - cosAngle)
    );
}

float2[] vertexPositions = {
    float2(-1.0,  1.0),
    float2( 1.0,  1.0),
    float2( 1.0, -1.0),
    float2(-1.0, -1.0)
};

uint[] indices = {
    0, 1, 2,
    0, 2, 3
};

[shader("vertex")]
VertexOutput main(in uint vID : SV_VertexID, uniform float time)
{

	float angle = time + vID * (6.28318530718 / 4.0);
    float radius = 1.0;
    
    uint idx = indices[vID];
    float2 pos = vertexPositions[idx];
    float2x2 rotation = float2x2(
        float2(cos(angle), -sin(angle)),
        float2(sin(angle), cos(angle))
    );
    pos = mul(rotation, pos);

	float x = pos.x * (9.0/16.0);
	float y = pos.y;

	
	VertexOutput output;
    output.position = float4(x, y, 0.5, 1.0);
    output.color = HueShiftFast(float3(1.0, 0.0, 0.0), time + vID * (6.28318530718 / 4.0));// float3((vID % 3) / 2.0, ((vID + 1) % 3) / 2.0, ((vID + 2) % 3) / 2.0);
    output.uv = vertexPositions[idx] * 0.5 + 0.5;   
	
	return output;
}

[shader("pixel")]
float4 main(in VertexOutput input, uniform float time, uniform Sampler2D.Handle tex) : SV_TARGET<0>
{
	return tex.Sample(input.uv);
}