struct VertexOutput
{
	float4 position : SV_POSITION;
	float3 color : COLOR;
};

[shader("vertex")]
VertexOutput main(in uint vID : SV_VertexID, uniform float time)
{
	float angle = time + vID * (3.1415 / 2.0);
	float radius = 0.5;
	float x = radius * cos(angle);
	float y = radius * sin(angle);
	
	VertexOutput output;
    output.position = float4(x, y, 0.5, 1.0);
    output.color = float3(1.0);// float3((vID % 3) / 2.0, ((vID + 1) % 3) / 2.0, ((vID + 2) % 3) / 2.0);
	
	return output;
}

[shader("pixel")]
float4 main(in VertexOutput input) : SV_TARGET
{
	return float4(input.color, 1.0);
}