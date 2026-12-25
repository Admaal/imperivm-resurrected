// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
// The light of the hour (light.hlsl draws it, small) over the land: it multiplies what is drawn, twice (the picture has half
// of the light). size: 1 / the back buffer's.
Texture2D<float4> light : register(t0);
SamplerState smp : register(s0);
cbuffer Params : register(b0) { float4 size; };
float4 VS(uint id : SV_VertexID) : SV_Position {
	float2 k = float2(id & 1, id >> 1);
	return float4(k.x * 2 - 1, 1 - k.y * 2, 0, 1);
}
float4 PS(float4 pos : SV_Position) : SV_Target { return float4(light.SampleLevel(smp, pos.xy * size.xy, 0).rgb, 1); }
