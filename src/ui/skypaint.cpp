// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "ui/skypaint.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace optionsui {
namespace {

// The numbers of the match's own drawing (app/worldgpu.cpp).
const float kDropsEvery = 600, kFlakesEvery = 330, kSplashesEvery = 1800;
const float kSlantStill = 0.07f, kSlantBlown = 0.55f, kFlakesBlown = 210, kFlamesBlown = 0.38f;
const float kFlashLight[3] = {0.62f, 0.7f, 0.85f};
const float kBlazeByDay = 0.4f;
const int kNoiseSide = 128, kNoiseCells = 8;
// The light is worked out in dots of this many pixels a side: it is soft.
const int kLightShrink = 4;
// A preview is small: what falls is drawn as on a screen this many pixels wide, no larger than in the match nor so small that it is not seen.
const float kFallWidth = 560, kFallLeast = 0.7f;

struct Rgb {
	float r = 0, g = 0, b = 0;
};

float Saturate(float v) { return std::clamp(v, 0.0f, 1.0f); }
float Mix(float a, float b, float t) { return a + (b - a) * t; }
Rgb Mix(const Rgb &a, const Rgb &b, float t) { return {Mix(a.r, b.r, t), Mix(a.g, b.g, t), Mix(a.b, b.b, t)}; }
float Smooth(float from, float to, float v)
{
	const float t = Saturate((v - from) / (to - from));
	return t * t * (3 - 2 * t);
}
// Those of the library are calls, and here there is one or more for each pixel.
float Floor(float v)
{
	const float whole = static_cast<float>(static_cast<int>(v));
	return whole > v ? whole - 1 : whole;
}
float Fract(float v) { return v - Floor(v); }
float Length(float x, float y) { return std::sqrt(x * x + y * y); }

struct Dice4 {
	float x, y, z, w;
};
// Dice of the shaders.
Dice4 Dice(float nx, float ny)
{
	Dice4 p = {Fract(nx * 0.1031f), Fract(ny * 0.1030f), Fract(nx * 0.0973f), Fract(ny * 0.1099f)};
	const float d = p.x * (p.w + 33.33f) + p.y * (p.z + 33.33f) + p.z * (p.x + 33.33f) + p.w * (p.y + 33.33f);
	p = {p.x + d, p.y + d, p.z + d, p.w + d};
	return {Fract((p.x + p.y) * p.z), Fract((p.x + p.z) * p.y), Fract((p.y + p.z) * p.w), Fract((p.z + p.w) * p.x)};
}

struct Canvas {
	uint32_t *px;
	int w, h;
	float scale;

	// The colour `c` over the pixel, that lets through 1 - `a` of it: premultiplied, 1 being white.
	void Over(int x, int y, const Rgb &c, float a) const
	{
		uint32_t &to = px[static_cast<size_t>(y) * w + x];
		const float left = 1 - a;
		const auto one = [&](int shift, float v) { return static_cast<uint32_t>(std::clamp(static_cast<float>(to >> shift & 255) * left + v * 255, 0.0f, 255.0f)) << shift; };
		to = one(16, c.r) | one(8, c.g) | one(0, c.b);
	}
	// Each pixel of it between these edges, that may be out of the picture, by its middle.
	template <class F> void Each(float left, float top, float right, float bottom, F &&at) const
	{
		const auto within = [](float v, int most) { return static_cast<int>(std::clamp(v, 0.0f, static_cast<float>(most))); };
		const int x0 = within(Floor(left), w), x1 = within(std::ceil(right), w), y0 = within(Floor(top), h), y1 = within(std::ceil(bottom), h);
		for (int y = y0; y < y1; y++) {
			for (int x = x0; x < x1; x++) at(x, y, static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f);
		}
	}
};

// Turbulence and plain noise that repeats: MakeNoise of app/worldgpu.cpp.
struct NoiseTable {
	std::vector<float> turbulence, plain;
	NoiseTable()
	{
		const auto dice = [](int x, int y, int cells) {
			uint32_t h = static_cast<uint32_t>((x % cells) + (y % cells) * cells + cells * 7919) * 2654435761u;
			h = (h ^ h >> 15) * 2246822519u;
			return static_cast<float>((h ^ h >> 13) & 0xffff) / 65535;
		};
		const auto noise = [&](int x, int y, int cells) {
			const int cell = kNoiseSide / cells, cx = x / cell, cy = y / cell;
			const float fx = Smooth(0, 1, static_cast<float>(x % cell) / static_cast<float>(cell)), fy = Smooth(0, 1, static_cast<float>(y % cell) / static_cast<float>(cell));
			return Mix(Mix(dice(cx, cy, cells), dice(cx + 1, cy, cells), fx), Mix(dice(cx, cy + 1, cells), dice(cx + 1, cy + 1, cells), fx), fy);
		};
		for (int i = 0; i < kNoiseSide * kNoiseSide; i++) {
			const int x = i % kNoiseSide, y = i / kNoiseSide;
			plain.push_back(noise(x, y, kNoiseCells));
			turbulence.push_back(0.55f * plain.back() + 0.29f * noise(x, y, 2 * kNoiseCells) + 0.16f * noise(x, y, 4 * kNoiseCells));
		}
	}
	static float At(const std::vector<float> &of, float x, float y)
	{
		x = x * kNoiseSide / kNoiseCells - 0.5f;
		y = y * kNoiseSide / kNoiseCells - 0.5f;
		const float left = Floor(x), top = Floor(y);
		const int x0 = static_cast<int>(left) & (kNoiseSide - 1), y0 = static_cast<int>(top) & (kNoiseSide - 1), x1 = (x0 + 1) & (kNoiseSide - 1), y1 = (y0 + 1) & (kNoiseSide - 1);
		const auto v = [&of](int cx, int cy) { return of[static_cast<size_t>(cy) * kNoiseSide + cx]; };
		return Mix(Mix(v(x0, y0), v(x1, y0), x - left), Mix(v(x0, y1), v(x1, y1), x - left), y - top);
	}
};
const NoiseTable &Noises()
{
	static const NoiseTable table;
	return table;
}

Rgb ColorOf(uint32_t abgr) { return {static_cast<float>(abgr & 255) / 255, static_cast<float>(abgr >> 8 & 255) / 255, static_cast<float>(abgr >> 16 & 255) / 255}; }

struct Flicker {
	float t, beat;
};
Flicker FlickerOf(const WorldLight &l, float seconds)
{
	const float t = seconds + l.phase * 40;
	return {t, 0.5f * std::sin(t * 7.3f) + 0.3f * std::sin(t * 12.7f + 1.3f) + 0.2f * std::sin(t * 23.1f + 4)};
}

// The torches' foot under the flame, in heights of it, and how the light lies on the ground (light.hlsl).
const float kFoot = 1.4f, kFlat = 0.71f;

// The light of the hour with what the fires add to it, over the picture (light.hlsl and shade.hlsl). `flash` is that of the lightning.
void Shade(const Canvas &c, const WorldSky &sky, float flash, const SkyThings &things, float seconds)
{
	if (!sky.Shades() && flash <= 0 && things.blazeLights.empty()) return;
	const int w = c.w / kLightShrink + 2, h = c.h / kLightShrink + 2;
	// Half of the light, as there: it stops at twice the day's.
	const Rgb hour = {std::min((sky.light[0] + flash * kFlashLight[0]) / 2, 1.0f), std::min((sky.light[1] + flash * kFlashLight[1]) / 2, 1.0f), std::min((sky.light[2] + flash * kFlashLight[2]) / 2, 1.0f)};
	std::vector<Rgb> light(static_cast<size_t>(w) * h, hour);
	const Canvas dots = {nullptr, w, h, c.scale / kLightShrink};
	const auto fires = [&](const std::vector<WorldLight> &of, float shows, bool join) {
		if (shows <= 0) return;
		for (const WorldLight &l : of) {
			const float beat = FlickerOf(l, seconds).beat, reach = l.reach * (1 + 0.03f * beat) * dots.scale;
			const float strong = shows * 0.5f * static_cast<float>(l.color >> 24) / 255 * (1 + 0.09f * beat);
			if (reach <= 0) continue;
			const Rgb color = ColorOf(l.color);
			// Each dot is where its first pixel's corner is, so that they are joined without a jump.
			const float x = l.x * dots.scale + 0.5f, y = (l.y + kFoot * std::max(l.flame, 0.0f)) * dots.scale + 0.5f;
			dots.Each(x - reach, y - reach * kFlat, x + reach, y + reach * kFlat, [&](int dx, int dy, float px, float py) {
				const float ax = (px - x) / reach, ay = (py - y) / (reach * kFlat), a = Saturate(1 - ax * ax - ay * ay), k = strong * a * a;
				Rgb &to = light[static_cast<size_t>(dy) * w + dx];
				const auto add = [&](float &v, float more) { v = std::min(1.0f, join ? more + v * (1 - more) : v + more); };
				add(to.r, color.r * k);
				add(to.g, color.g * k);
				add(to.b, color.b * k);
			});
		}
	};
	fires(things.lights, sky.night, false);
	fires(things.blazeLights, kBlazeByDay + (1 - kBlazeByDay) * sky.night, true);
	// 8.8 numbers, twice the light: each row of dots is a pair of ends for the pixels between.
	struct Part {
		int v[3];
	};
	std::vector<Part> row(static_cast<size_t>(w));
	for (int y = 0; y < c.h; y++) {
		const int at = y / kLightShrink;
		const float fy = static_cast<float>(y % kLightShrink) / kLightShrink;
		for (int x = 0; x < w; x++) {
			const Rgb l = Mix(light[static_cast<size_t>(at) * w + x], light[static_cast<size_t>(at + 1) * w + x], fy);
			row[x] = {{static_cast<int>(l.r * 512), static_cast<int>(l.g * 512), static_cast<int>(l.b * 512)}};
		}
		uint32_t *px = c.px + static_cast<size_t>(y) * c.w;
		for (int x = 0; x < c.w; x += kLightShrink) {
			const Part &a = row[x / kLightShrink], &b = row[x / kLightShrink + 1];
			int l[3], step[3];
			for (int i = 0; i < 3; i++) {
				l[i] = a.v[i];
				step[i] = (b.v[i] - a.v[i]) / kLightShrink;
			}
			for (int at1 = x; at1 < std::min(x + kLightShrink, c.w); at1++) {
				const uint32_t was = px[at1];
				const int red = std::min(255, (static_cast<int>(was >> 16 & 255) * l[0] + 128) >> 8), green = std::min(255, (static_cast<int>(was >> 8 & 255) * l[1] + 128) >> 8);
				const int blue = std::min(255, (static_cast<int>(was & 255) * l[2] + 128) >> 8);
				px[at1] = static_cast<uint32_t>(red << 16 | green << 8 | blue);
				for (int i = 0; i < 3; i++) l[i] += step[i];
			}
		}
	}
}

struct Lit {
	int x, y;
	Rgb color;
	float a;
};

// What is dark in the picture inside the frame of each window that is up (Window of sprite.hlsl), with the light of its lamp: read before the hour darkens it.
std::vector<Lit> Windows(const Canvas &c, const SkyThings &things, float seconds)
{
	std::vector<Lit> out;
	for (const LitWindow &house : things.windows) {
		const HouseWindow &o = house.window;
		if (house.light <= 0) continue;
		const float x = (house.x + o.x) * c.scale, y = (house.y + o.y) * c.scale, lean = static_cast<float>(o.lean) / 100;
		const float hw = o.w * c.scale / 2, hh = o.h * c.scale / 2, tall = hh + std::fabs(lean) * hw;
		const float flicker = house.light * (0.93f + 0.07f * std::sin(seconds * 5.3f + static_cast<float>(o.x)));
		c.Each(x - hw - 1, y - tall - 1, x + hw + 1, y + tall + 1, [&](int px, int py, float mx, float my) {
			const float qx = mx - x, qy = my - y - qx * lean, inside = Saturate(0.75f - std::max(std::fabs(qx) - hw, std::fabs(qy) - hh));
			const uint32_t was = c.px[static_cast<size_t>(py) * c.w + px];
			const float bright = (0.3f * static_cast<float>(was >> 16 & 255) + 0.59f * static_cast<float>(was >> 8 & 255) + 0.11f * static_cast<float>(was & 255)) / 255;
			const float a = inside * (1 - Smooth(0.13f, 0.24f, bright)) * 0.94f * flicker;
			if (a <= 0) return;
			const float lamp = Saturate(1.15f - Length(qx / (hw * 1.5f), (qy - hh * 0.35f) / (hh * 1.5f))), k = 0.62f + 0.38f * lamp;
			out.push_back({px, py, {k * a, (0.64f * k + 0.1f * lamp * lamp) * a, (0.28f * k + 0.09f * lamp * lamp) * a}, a});
		});
	}
	return out;
}

// The torches and the hearths, over the world (light.hlsl).
void Flames(const Canvas &c, const WorldSky &sky, const std::vector<WorldLight> &lights, float seconds)
{
	const float shows = Saturate(sky.night * 2);
	if (sky.night <= 0) return;
	for (const WorldLight &l : lights) {
		const float tall = std::fabs(l.flame) * c.scale;
		if (tall < 1.5f) continue;
		const Flicker f = FlickerOf(l, seconds);
		const Rgb color = ColorOf(l.color);
		const float x = l.x * c.scale, y = l.y * c.scale;
		c.Each(x - 1.05f * tall, y - 1.5f * tall, x + 1.05f * tall, y + kFoot * tall, [&](int px, int py, float mx, float my) {
			const float ax = (mx - x) / tall, ay = (y - my) / tall;
			const float stick = l.flame > 0 && std::fabs(ax) <= std::max(0.07f, 0.5f / tall) && ay <= 0.12f && ay >= -kFoot ? 1.0f : 0.0f;
			const float sway = (0.13f * std::sin(f.t * 9 + ay * 5) - kFlamesBlown * sky.wind) * Saturate(ay);
			const float bx = (ax - sway) / (0.34f * std::sqrt(Saturate(ay + 0.12f)) * (1.12f - ay) * (1 + 0.1f * f.beat) + 1e-3f);
			const float body = ay > -0.12f && ay < 1.12f ? Saturate(1.25f - bx * bx) : 0;
			const Rgb hot = Mix(Rgb{1, 0.42f, 0.08f}, Rgb{1, 0.93f, 0.62f}, Saturate(1.1f - bx * bx - ay * 0.9f));
			float halo = Saturate(1 - Length(ax * 1.35f, (ay - 0.35f) * 0.9f));
			halo *= 0.35f * halo * sky.night;
			const Rgb own = body > 0 ? Rgb{hot.r * body, hot.g * body, hot.b * body} : Rgb{0.23f * stick, 0.14f * stick, 0.08f * stick};
			c.Over(px, py, {own.r * shows + color.r * halo, own.g * shows + color.g * halo, own.b * shows + color.b * halo}, std::max(body, stick) * shows);
		});
	}
}

// The burning buildings (blaze.hlsl): the puffs of the smoke of each and, over them, its flames and its sparks.
void Blazes(const Canvas &c, const WorldSky &sky, const std::vector<WorldBlaze> &blazes, float seconds)
{
	const int kPieces = 10, kPuffs = 7;
	if (blazes.empty()) return;
	const NoiseTable &noises = Noises();
	const auto turbulence = [&noises](float x, float y) { return NoiseTable::At(noises.turbulence, x, y); };
	const auto noise = [&noises](float x, float y) { return NoiseTable::At(noises.plain, x, y); };
	for (const bool flames : {false, true}) {
		for (const WorldBlaze &b : blazes) {
			if (b.tall * c.scale < 2) continue;
			for (int piece = 0; piece < (flames ? kPieces : kPuffs); piece++) {
				const Dice4 own = Dice(static_cast<float>(piece) * 7.3f + 1, b.phase * 91.7f);
				const float lives = seconds * (flames ? 0.45f + 0.3f * own.x : 0.13f + 0.04f * own.x) + own.y + static_cast<float>(piece) / static_cast<float>(flames ? kPieces : kPuffs);
				const float t = Fract(lives);
				const Dice4 d = Dice(static_cast<float>(piece) + 17 * Floor(lives), b.phase * 57.3f);
				const float x = b.x * c.scale, y = b.y * c.scale, tall = b.tall * c.scale;
				if (flames && !piece) {
					const float hw = tall * 0.95f, hh = tall * 0.85f, seed = b.phase * 60 + 3, cy = y + tall * 0.2f - hh;
					c.Each(x - hw - sky.wind * tall * 0.8f, cy - hh, x + hw, cy + hh, [&](int px, int py, float mx, float my) {
						const float ky = (my - cy) / hh, up = (1 - ky) * 0.5f;
						float ax = (mx - x + sky.wind * tall * 0.4f * (1 - ky)) / hw;
						if (std::fabs(ax) > 1) return;
						ax += (noise(seed, up * 2.2f - seconds * 1.3f) - 0.5f) * 0.55f * up;
						const float mound = 1 - ax * ax * (1.15f + 1.6f * up);
						if (mound <= 0) return;
						// As hot as it can be here, it would not be seen.
						if (1.35f * Saturate(mound * 1.3f) + 0.42f * Saturate(mound) * Saturate(1 - up * 2.6f) - up * 0.88f <= 0.03f) return;
						const float n = turbulence(ax * 3.1f + seed, up * 2.1f - seconds * 1.9f), fine = noise(ax * 9 - seed, up * 6 - seconds * 3.7f);
						float heat = (n * 1.25f + fine * 0.22f - 0.12f) * Saturate(mound * 1.3f) + 0.42f * Saturate(mound) * Saturate(1 - up * 2.6f) - up * 0.88f;
						heat *= Saturate((up - 0.13f * ax * ax) * 8) * Saturate(mound * 3);
						const float a = Smooth(0.03f, 0.2f, heat);
						if (a <= 0) return;
						const Rgb hot = Mix(Mix(Rgb{0.75f, 0.1f, 0.01f}, Rgb{1, 0.45f, 0.06f}, Smooth(0.06f, 0.32f, heat)), Rgb{1, 0.86f, 0.42f}, Smooth(0.3f, 0.78f, heat));
						c.Over(px, py, {hot.r * a, hot.g * a, hot.b * a}, a * 0.75f);
					});
					continue;
				}
				if (flames) {
					if (c.scale < 0.45f) continue;
					const float r = std::max((0.9f + 0.5f * d.y) * c.scale, 0.8f);
					const float sx = x + ((d.x - 0.5f) * tall * 0.8f + std::sin(seconds * 3 + own.z * 40) * 7 * t * c.scale) - sky.wind * tall * 3.5f * t * t, sy = y - tall * (0.3f + (1.3f + 1.4f * d.z) * t);
					const float strong = Saturate(t * 9) * (1 - t);
					c.Each(sx - r, sy - r, sx + r, sy + r, [&](int px, int py, float mx, float my) {
						const float ax = (mx - sx) / r, ay = (my - sy) / r, a = strong * Saturate(1.6f - 1.6f * (ax * ax + ay * ay));
						c.Over(px, py, {a, (0.62f - 0.35f * t) * a, (0.18f - 0.12f * t) * a}, a * 0.3f);
					});
					continue;
				}
				const float r = tall * (0.42f + 0.75f * t) * (0.8f + 0.4f * d.y), up = tall * (2.6f + 1.8f * b.smoke);
				const float sx = x + (d.x - 0.5f) * tall * (0.45f + 0.7f * t) + 5 * std::sin(seconds * 0.9f + own.z * 6.3f) * t * c.scale - sky.wind * tall * 5 * t * t;
				const float sy = y - tall * 0.55f - up * t * (1 - 0.35f * sky.wind), near1 = std::pow(1 - t, 6.0f), grey = Mix(0.07f, 0.24f, t);
				const Rgb color = {grey * sky.light[0] + 0.42f * near1, grey * sky.light[1] + 0.16f * near1, grey * sky.light[2] + 0.03f * near1};
				const float thick = 0.86f * b.smoke * Saturate(t * 7) * std::pow(1 - t, 1.2f), seed = own.z * 50 + 3;
				if (thick < 0.02f) continue;
				// It is soft and covers the most: worked out for each four pixels.
				const Canvas half = {nullptr, (c.w + 1) / 2, (c.h + 1) / 2, c.scale / 2};
				half.Each((sx - r) / 2, (sy - r) / 2, (sx + r) / 2, (sy + r) / 2, [&](int px, int py, float mx, float my) {
					const float ax = (mx * 2 - sx) / r, ay = (my * 2 - sy) / r, far2 = ax * ax + ay * ay;
					if (far2 >= 1) return;
					const float a = thick * (1 - Smooth(0.25f, 1, std::sqrt(far2))) * Saturate(0.25f + 1.25f * turbulence(ax * 1.6f + seed, ay * 1.6f + seed + seconds * 0.35f));
					for (int y1 = py * 2; y1 < std::min(py * 2 + 2, c.h); y1++) {
						for (int x1 = px * 2; x1 < std::min(px * 2 + 2, c.w); x1++) c.Over(x1, y1, {color.r * a, color.g * a, color.b * a}, a);
					}
				});
			}
		}
	}
}

// The rain and the snow (weather.hlsl). `flash` lights them too.
void Falling(const Canvas &c, const WorldSky &sky, float flash, float seconds)
{
	if (!sky.Falls()) return;
	const float px = std::clamp(static_cast<float>(c.w) / kFallWidth, kFallLeast, 1.0f), roomX = static_cast<float>(c.w) + 90 * px, roomY = static_cast<float>(c.h) + 90 * px;
	const float slant = kSlantStill + (kSlantBlown - kSlantStill) * sky.wind;
	const Rgb light = {std::min(sky.light[0] + 0.5f * flash, 1.2f), std::min(sky.light[1] + 0.5f * flash, 1.2f), std::min(sky.light[2] + 0.5f * flash, 1.2f)};
	const auto count = [&](float hard, float every) { return static_cast<int>(hard * static_cast<float>(c.w) * static_cast<float>(c.h) / (px * px * every)); };
	const auto idX = [](int n) { return static_cast<float>(n % 509); };
	const auto idY = [](int n) { return static_cast<float>(n / 509); };
	const Rgb water = {0.80f * light.r, 0.87f * light.g, 0.95f * light.b}, ice = {0.95f * light.r, 0.97f * light.g, light.b};
	const auto put = [&](int x, int y, const Rgb &color, float a) {
		if (a > 0) c.Over(x, y, {color.r * a, color.g * a, color.b * a}, a);
	};
	for (int n = count(sky.rain, kDropsEvery); n-- > 0;) {
		const Dice4 d = Dice(idX(n) + 3.7f, idY(n) + 3.7f);
		const int of = n % 8;
		const float tall = (of == 0 ? 38.0f : of < 3 ? 26.0f : 17.0f) * px, fast = of == 0 ? 1250.0f : of < 3 ? 980.0f : 760.0f, thin = (of == 0 ? 1.45f : of < 3 ? 1.2f : 1.05f) * px;
		const float strong = of == 0 ? 0.55f : of < 3 ? 0.42f : 0.3f, turns = d.y + seconds * fast * px * (0.85f + 0.3f * d.z) / roomY, turn = Floor(turns);
		const float y = (turns - turn) * roomY, x = Fract(Dice(idX(n) + turn * 7, idY(n) + turn * 7).x - y * slant / roomX) * roomX;
		const float long1 = Length(slant, 1.0f), alongX = -slant / long1, alongY = 1 / long1, mx = x - 45 * px, my = y - 45 * px;
		const float reachX = std::fabs(alongX) * tall / 2 + thin + 1, reachY = tall / 2 + 1;
		c.Each(mx - reachX, my - reachY, mx + reachX, my + reachY, [&](int ix, int iy, float fx, float fy) {
			const float along = (fx - mx) * alongX + (fy - my) * alongY, across = (fx - mx) * alongY - (fy - my) * alongX, k = along / tall + 0.5f;
			if (k >= 0 && k <= 1) put(ix, iy, water, k * Saturate(thin - std::fabs(across)) * strong);
		});
	}
	for (int n = count(sky.rain, kSplashesEvery); n-- > 0;) {
		const Dice4 d = Dice(idX(n) + 3.7f, idY(n) + 3.7f);
		const float beat = seconds * 1.7f + d.x * 9, turn = Floor(beat), t = (beat - turn) * 3;
		if (t >= 1) continue;
		const Dice4 at = Dice(idX(n) + turn * 13, idY(n) + turn * 13);
		const float r = (1 + 5 * t) * c.scale, x = at.x * roomX - 45 * px, y = at.y * roomY - 45 * px;
		c.Each(x - r - 2, y - (r + 2) * 0.7f, x + r + 2, y + (r + 2) * 0.7f, [&](int ix, int iy, float fx, float fy) {
			put(ix, iy, water, Saturate(1 - std::fabs(Length(fx - x, (fy - y) / 0.7f) - r) * 0.9f) * 0.42f * (1 - t));
		});
	}
	for (int n = count(sky.snow, kFlakesEvery); n-- > 0;) {
		const Dice4 d = Dice(idX(n) + 3.7f, idY(n) + 3.7f);
		const int of = n % 20;
		const float r = (of == 0 ? 3.4f : of < 4 ? 2.5f : of < 10 ? 1.8f : 1.3f) * (0.6f + 0.6f * d.z) * px, fast = of == 0 ? 66.0f : of < 4 ? 48.0f : of < 10 ? 35.0f : 25.0f;
		const float strong = of == 0 ? 0.95f : of < 4 ? 0.88f : of < 10 ? 0.75f : 0.6f;
		// The wind at its middling strength: what the gusts have taken them adds up, and each picture is drawn from the time alone.
		const float blown = seconds * kFlakesBlown * 0.4f;
		const float x = Fract((d.x * roomX + (11 * std::sin(seconds * (0.4f + 0.5f * d.w) + d.x * 40) - blown) * px) / roomX) * roomX - 45 * px;
		const float y = Fract((d.y * roomY + seconds * fast * (0.8f + 0.4f * d.w) * px) / roomY) * roomY - 45 * px;
		c.Each(x - r - 1, y - r - 1, x + r + 1, y + r + 1, [&](int ix, int iy, float fx, float fy) {
			put(ix, iy, ice, Saturate((r - Length(fx - x, fy - y)) / std::max(r * 0.6f, 0.8f)) * strong);
		});
	}
}

// The bolt of a stroke, from over the picture to its foot (bolt.hlsl).
void Bolt(const Canvas &c, const LightningNow &l)
{
	const float kWide = 230, size = std::clamp(static_cast<float>(c.w) / kFallWidth, kFallLeast, 1.0f), shape = static_cast<float>(l.shape & 1023);
	const float footX = l.x * static_cast<float>(c.w), footY = l.y * static_cast<float>(c.h);
	const auto dice = [&](float n) { return Fract(std::sin(n * 12.9898f + shape * 7.233f) * 43758.5453f); };
	const auto turns = [&](float y, float step, float wide, float seed) {
		const float n = Floor(y / step);
		return (Mix(dice(n + seed), dice(n + 1 + seed), y / step - n) - 0.5f) * wide;
	};
	const auto path = [&](float y) { return Saturate(y / 90) * (turns(y, 97, 150, 0) + turns(y, 41, 46, 31)) + turns(y, 15, 13, 67) * Saturate(y / 20); };
	const auto line = [](float d, float core, float glow) {
		d = std::fabs(d);
		return Saturate(core + 0.7f - d) + 0.42f * std::exp(-d / glow) + 0.12f * std::exp(-d / (glow * 4));
	};
	const int bottom = std::min(c.h, static_cast<int>(footY + 60 * size) + 1), left = std::max(0, static_cast<int>(footX - kWide * size)), right = std::min(c.w, static_cast<int>(footX + kWide * size) + 1);
	for (int y = 0; y < bottom; y++) {
		const float py = (footY - static_cast<float>(y) - 0.5f) / size, main = py > 0 ? path(py) : 0;
		// Where its two branches are at this height and how strong, 0 where there is none.
		float branch[2] = {}, strong[2] = {};
		for (int n = 0; n < 2; n++) {
			const float of = static_cast<float>(n), from = 170 + 210 * of + 120 * dice(200 + of), down = from - py, lasts = 110 + 90 * dice(210 + of);
			if (down <= 0 || down >= lasts) continue;
			branch[n] = path(from) + (dice(220 + of) > 0.5f ? 1.0f : -1.0f) * down * (0.5f + 0.5f * dice(230 + of)) + turns(down, 23, 26, 240 + 40 * of) * Saturate(down / 15);
			strong[n] = (1 - down / lasts) * 0.7f;
		}
		for (int x = left; x < right; x++) {
			const float px = (static_cast<float>(x) + 0.5f - footX) / size;
			float light = py > 0 ? line(px - main, 1.3f, 7) : 0;
			for (int n = 0; n < 2; n++) {
				if (strong[n] > 0) light += strong[n] * line(px - branch[n], 0.4f, 4);
			}
			light += 0.75f * std::exp(-Length(px, py * 1.6f) / 26);
			light *= l.bolt * Saturate((kWide - std::fabs(px)) / 60) * Saturate((py + 60) / 50);
			const float white = Saturate(light - 0.8f) * 0.4f;
			if (light > 0.004f) c.Over(x, y, {0.78f * light + white, 0.86f * light + white, light + white}, 0);
		}
	}
}
}

void PaintSky(uint32_t *px, int w, int h, float scale, const WorldSky &sky, const LightningNow &lightning, const SkyThings &things, double seconds)
{
	if (w <= 0 || h <= 0 || scale <= 0) return;
	const Canvas c = {px, w, h, scale};
	// As there, they begin again before the seconds lose their decimals.
	const float t = static_cast<float>(std::fmod(seconds, 600.0));
	const std::vector<Lit> windows = Windows(c, things, t);
	Shade(c, sky, lightning.flash, things, t);
	for (const Lit &l : windows) c.Over(l.x, l.y, l.color, l.a);
	Flames(c, sky, things.lights, t);
	Blazes(c, sky, things.blazes, t);
	Falling(c, sky, lightning.flash, t);
	if (lightning.bolt > 0) Bolt(c, lightning);
}

}
