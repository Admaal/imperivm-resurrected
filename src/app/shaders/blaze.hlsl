// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
// The fires of the buildings that are hit (WorldBlaze), kPieces instances each, premultiplied: with look.z 0 the puffs of their smoke, that are born at the foot,
// go up as the wind lets them and are born again; with 1 the flames of each, all one piece, and its sparks.
// cam, ndc: as for the sprites; look.x: the brightness; look.y: the seconds; look.w: how hard it blows; hour: what the light leaves of each colour.
// Turbulence and plain noise of kNoiseCells cells a side, that repeats (MakeNoise of worldgpu.cpp).
Texture2D<float2> noise : register(t0);
SamplerState tiled : register(s0);
cbuffer Sprites : register(b0) { float4 cam; float4 ndc; float4 look; float4 hour; };
struct VIn { float2 at : AT; float tall : TALL; float smoke : SMOKE; float phase : PHASE; uint vid : SV_VertexID; uint n : SV_InstanceID; };
struct VOut { float4 pos : SV_Position; float2 p : TEXCOORD0; nointerpolation float4 color : COLOR0; nointerpolation float2 own : TEXCOORD1; };
// Of its pieces, those that are puffs of smoke: they cover the most.
static const uint kPieces = 10, kPuffs = 7;
static const float kNoiseCells = 8;
float4 Dice(float2 n) {
	float4 p = frac(n.xyxy * float4(0.1031, 0.1030, 0.0973, 0.1099));
	p += dot(p, p.wzxy + 33.33);
	return frac((p.xxyz + p.yzzw) * p.zywx);
}
VOut VS(VIn i) {
	float2 k = float2(i.vid & 1, i.vid >> 1) * 2 - 1, from, size;
	uint piece = i.n % kPieces;
	bool flames = look.z > 0, body = flames && piece == 0;
	float4 own = Dice(float2(piece * 7.3 + 1, i.phase * 91.7));
	float lives = look.y * (flames ? 0.45 + 0.3 * own.x : 0.13 + 0.04 * own.x) + own.y + piece / (float)(flames ? kPieces : kPuffs);
	float t = frac(lives);
	float4 d = Dice(float2(piece + 17 * floor(lives), i.phase * 57.3));
	bool hide = i.tall * cam.w < 2 || (!flames && piece >= kPuffs);
	VOut o;
	o.own = float2(own.z * 50 + 3, -1);
	if (body) {
		size = i.tall * float2(0.95, 0.85);
		from = float2(-look.w * i.tall * 0.4 * (1 - k.y), i.tall * 0.2 - size.y);
		o.color = float4(1, 1, 1, 1);
		o.own = float2(i.phase * 60 + 3, 1);
	}
	else if (flames) {
		// A spark: a dot that never gets smaller than the eye sees.
		size = max(0.9 + 0.5 * d.y, 0.8 / cam.w);
		from = float2((d.x - 0.5) * i.tall * 0.8 + sin(look.y * 3 + own.z * 40) * 7 * t, -i.tall * (0.3 + (1.3 + 1.4 * d.z) * t));
		from.x -= look.w * i.tall * 3.5 * t * t;
		o.color = float4(1, 0.62 - 0.35 * t, 0.18 - 0.12 * t, saturate(t * 9) * (1 - t));
		hide = hide || cam.w < 0.45;
	}
	else {
		float up = i.tall * (2.6 + 1.8 * i.smoke);
		size = i.tall * (0.42 + 0.75 * t) * (0.8 + 0.4 * d.y);
		from = float2((d.x - 0.5) * i.tall * (0.45 + 0.7 * t) + 5 * sin(look.y * 0.9 + own.z * 6.3) * t, -i.tall * 0.55 - up * t * (1 - 0.35 * look.w));
		from.x -= look.w * i.tall * 5 * t * t;
		// Over the flames it takes their colour.
		float near = pow(1 - t, 6);
		o.color = float4(lerp(0.07, 0.24, t) * hour.rgb + float3(0.42, 0.16, 0.03) * near, 0.86 * i.smoke * saturate(t * 7) * pow(1 - t, 1.2));
	}
	o.p = k;
	float2 p = i.at + from + k * size;
	o.pos = hide ? float4(0, 0, 0, 1) : float4((p * cam.xw + cam.yz) * ndc.xy + ndc.zw, 0, 1);
	return o;
}
float Turbulence(float2 p) { return noise.SampleLevel(tiled, p / kNoiseCells, 0).r; }
float Noise(float2 p) { return noise.SampleLevel(tiled, p / kNoiseCells, 0).g; }
float4 PS(VOut i) : SV_Target {
	[branch] if (look.z > 0) {
		[branch] if (i.own.y < 0) {
			float a = i.color.a * saturate(1.6 - 1.6 * dot(i.p, i.p));
			return float4(i.color.rgb * a * look.x, a * 0.3);
		}
		// Turbulence, taller than wide, that goes up faster than the fire dies out in it: the tongues and what they leave loose are where it is still hot.
		float up = (1 - i.p.y) * 0.5, x = i.p.x, t = look.y;
		x += (Noise(float2(i.own.x, up * 2.2 - t * 1.3)) - 0.5) * 0.55 * up;
		float n = Turbulence(float2(x * 3.1 + i.own.x, up * 2.1 - t * 1.9)), fine = Noise(float2(x * 9 - i.own.x, up * 6 - t * 3.7));
		float mound = 1 - x * x * (1.15 + 1.6 * up);
		float heat = (n * 1.25 + fine * 0.22 - 0.12) * saturate(mound * 1.3) + 0.42 * saturate(mound) * saturate(1 - up * 2.6) - up * 0.88;
		heat *= saturate((up - 0.13 * x * x) * 8) * saturate(mound * 3);
		float a = smoothstep(0.03, 0.2, heat);
		float3 c = lerp(float3(0.75, 0.1, 0.01), float3(1, 0.45, 0.06), smoothstep(0.06, 0.32, heat));
		c = lerp(c, float3(1, 0.86, 0.42), smoothstep(0.3, 0.78, heat));
		return float4(c * a * look.x, a * 0.75);
	}
	float r = length(i.p), n = Turbulence(i.p * 1.6 + i.own.x + float2(0, look.y * 0.35));
	float a = i.color.a * smoothstep(1, 0.25, r) * saturate(0.25 + 1.25 * n);
	return float4(i.color.rgb * a * look.x, a);
}
