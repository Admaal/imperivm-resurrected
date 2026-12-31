// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include "core/midmap.h"
#include "game/gameroom.h"
#include "mods/patchxml.h"

static const std::string kMedium =
	"<PlaceGameObjects perlin-id=\"height\" mapsize=\"16384\">\n"
	"  <ifdef id=\"villages\"><GameObj SetName=\"Hamlet\" mindist=\"2500\" minperplayer=\"1\" maxperplayer=\"3\" inf=\"42\"/></ifdef>\n"
	"  <ifdef id=\"outposts\"><GameObj class=\"Fort\" min=\"2\" max=\"3\" inf-max=\"9\" mindist=\"3000\"/></ifdef>\n"
	"  <!-- <GameObj class=\"Gone\" min=\"50\" max=\"50\"/> -->\n"
	"  <GameObj class=\"Tent\" min=\"3\" max=\"7\"/>\n"
	"  <GameObj class=\"Well\" min=\"1\" max=\"1\" mingroup=\"2\">\n"
	"    <RaceAlternative race=\"Gaul\" class=\"Shrine\"/>\n"
	"  </GameObj>\n"
	"</PlaceGameObjects>\n";
static const std::string kLarge =
	"<PlaceGameObjects perlin-id=\"height\" mapsize=\"32768\">\n"
	"  <ifdef id=\"strongholds\"><GameObj SetName=\"City\" minperplayer=\"1\" maxperplayer=\"2\" mindist=\"7000\"/></ifdef>\n"
	"  <GameObj SetName=\"Hamlet\"\n  minperplayer=\"2\" maxperplayer=\"5\" mindist=\"3000\"/>\n"
	"  <GameObj class=\"Fort\" min=\"4\" max= \"6\" mindist=\"4000\"/>\n"
	"  <GameObj class=\"Tent\" maxperplayer=\"3\"/>\n"
	"  <GameObj class=\"Well\" min=\"1\" max=\"2\" mingroup=\"9\"/>\n"
	"</PlaceGameObjects>\n";

static std::string File(const std::string &blocks)
{
	return "<placeobjects>\n<!-- <PlaceGameObjects mapsize=\"24576\"> -->\n<PlaceGameObjects mapsize=\"8192\"><GameObj class=\"Fort\" min=\"1\" max=\"1\"/></PlaceGameObjects>\n" + blocks +
		"</placeobjects>";
}

// The block added, or empty.
static std::string Added(const std::string &xml)
{
	const size_t at = xml.find("<PlaceGameObjects perlin-id=\"height\" mapsize=\"24576\">");
	if (at == std::string::npos) return "";
	const size_t end = xml.find("</PlaceGameObjects>", at);
	return end == std::string::npos ? "" : xml.substr(at, end - at);
}

static bool Has(const std::string &text, const std::string &part) { return text.find(part) != std::string::npos; }

static void ReducesLarge()
{
	CHECK_EQ(MapSideFor(true, 32768, kRuleMidMap), 24576);
	CHECK_EQ(MapSideFor(true, 32768, kRuleMidMap | kRuleCheats | kSeasonBits), 24576);
	CHECK_EQ(MapSideFor(true, MapSideFor(true, 32768, kRuleMidMap), kRuleMidMap), 24576);
}

static void LeavesOthers()
{
	CHECK_EQ(MapSideFor(true, 8192, kRuleMidMap), 8192);
	CHECK_EQ(MapSideFor(true, 16384, kRuleMidMap), 16384);
	CHECK_EQ(MapSideFor(true, 32768, ~kRuleMidMap), 32768);
	CHECK_EQ(MapSideFor(false, 32768, kRuleMidMap), 32768);
}

static void BlockBetweenBoth()
{
	std::string xml = File(kMedium + kLarge);
	const std::string before = xml;
	CHECK_EQ(AddMidMapBlock(xml), 5);
	const std::string block = Added(xml);
	CHECK(Has(block, "<GameObj SetName=\"Hamlet\" mindist=\"2500\" minperplayer=\"2\" maxperplayer=\"4\" inf=\"42\"/>"));
	CHECK(Has(block, "<ifdef id=\"outposts\"><GameObj class=\"Fort\" min=\"3\" max=\"5\" inf-max=\"9\" mindist=\"3000\"/></ifdef>"));
	// Counted another way in the large map: the medium's, half as many again.
	CHECK(Has(block, "<GameObj class=\"Tent\" min=\"5\" max=\"11\"/>"));
	CHECK(Has(block, "<GameObj class=\"Well\" min=\"1\" max=\"2\" mingroup=\"2\">\n    <RaceAlternative race=\"Gaul\" class=\"Shrine\"/>"));
	// Only in the large map: half of them, inside their condition.
	CHECK(Has(block, "<ifdef id=\"strongholds\"><GameObj SetName=\"City\" minperplayer=\"0\" maxperplayer=\"1\" mindist=\"7000\"/></ifdef>"));
	CHECK(!Has(block, "min=\"75\""));
	// The rest of the file stays, and the blocks keep their places for the patches that count them.
	CHECK(xml.compare(0, before.size() - 15, before, 0, before.size() - 15) == 0);
	CHECK(xml.compare(xml.size() - 15, 15, "</placeobjects>") == 0);
	std::vector<std::string> errors;
	CHECK(PatchXmlText(xml, "<patch><set select=\"/placeobjects/PlaceGameObjects[4]\" ok=\"1\"/></patch>", errors));
	CHECK(errors.empty());
	CHECK(Has(xml, "mapsize=\"24576\" ok=\"1\""));
}

static void KeepsModObjects()
{
	std::string xml = File(kMedium + kLarge);
	std::vector<std::string> errors;
	CHECK(PatchXmlText(xml,
		"<patch><add select=\"/placeobjects/PlaceGameObjects[2]\"><GameObj class=\"ArcherFort\" min=\"2\" max=\"3\"/></add>"
		"<add select=\"/placeobjects/PlaceGameObjects[3]\"><GameObj class=\"ArcherFort\" min=\"4\" max=\"6\"/><GameObj class=\"Keep\" min=\"4\" max=\"5\"/></add></patch>",
		errors));
	CHECK_EQ(AddMidMapBlock(xml), 7);
	CHECK(Has(Added(xml), "<GameObj class=\"ArcherFort\" min=\"3\" max=\"5\"/>"));
	CHECK(Has(Added(xml), "<GameObj class=\"Keep\" min=\"2\" max=\"3\"/>"));
}

static void BlockOnce()
{
	std::string xml = File(kMedium + kLarge);
	CHECK(AddMidMapBlock(xml) > 0);
	const std::string once = xml;
	CHECK_EQ(AddMidMapBlock(xml), 0);
	CHECK_EQ(xml, once);
}

static void BlockNeedsBoth()
{
	for (const std::string &text : {File(kMedium), File(kLarge), std::string(), std::string("<placeobjects>"), File(kMedium + kLarge.substr(0, 90))}) {
		std::string xml = text;
		CHECK_EQ(AddMidMapBlock(xml), 0);
		CHECK_EQ(xml, text);
	}
}

// Every point of the map's grid gets its height from the drawing, and only those points.
static void ShapeFillsTheGrid()
{
	const float kUnset = -5.0f;
	std::vector<float> flat(kShapeSide * kShapeSide, 1.0f), out(kMidMapGrid * kMidMapGrid + 2, kUnset);
	StretchGrid(flat.data(), kShapeSide, out.data() + 1, kMidMapGrid);
	CHECK(out.front() == kUnset && out.back() == kUnset);
	int wrong = 0;
	for (size_t i = 1; i + 1 < out.size(); i++) wrong += out[i] != 1.0f;
	CHECK_EQ(wrong, 0);
}

static void ShapeKeepsItsPlace()
{
	// Land on the right half and the upper quarter.
	std::vector<float> shape(kShapeSide * kShapeSide), out(kMidMapGrid * kMidMapGrid);
	for (int y = 0; y < kShapeSide; y++)
		for (int x = 0; x < kShapeSide; x++) shape[y * kShapeSide + x] = x >= kShapeSide / 2 || y < kShapeSide / 4 ? 1.0f : 0.0f;
	StretchGrid(shape.data(), kShapeSide, out.data(), kMidMapGrid);
	int wrong = 0, outside = 0;
	for (int y = 0; y < kMidMapGrid; y++) {
		for (int x = 0; x < kMidMapGrid; x++) {
			const float v = out[y * kMidMapGrid + x];
			outside += !(v >= 0.0f && v <= 1.0f);
			// The points beside the coast may be in between.
			if (abs(x - kMidMapGrid / 2) < 2 || abs(y - kMidMapGrid / 4) < 2) continue;
			wrong += v != (x >= kMidMapGrid / 2 || y < kMidMapGrid / 4 ? 1.0f : 0.0f);
		}
	}
	CHECK_EQ(wrong, 0);
	CHECK_EQ(outside, 0);
	const float ramp[] = {0.0f, 1.0f, 0.0f, 1.0f};
	float four[16];
	StretchGrid(ramp, 2, four, 4);
	const float row[] = {0.0f, 0.25f, 0.75f, 1.0f};
	for (int i = 0; i < 16; i++) CHECK(four[i] == row[i % 4]);
}

static void BitIsFree()
{
	const unsigned mods = ((1u << kModOptionBits) - 1) * kModOptionFirstBit, game = 0x3ff;
	const unsigned others = kRuleBlindPick | kRuleFreeAttach | kRuleLockDiplomacy | kRuleCheats | kRuleNoTimers | kRuleFixedSpeed;
	CHECK_EQ(kRuleMidMap & (mods | game | others | kSeasonBits | kSiteMask), 0u);
	CHECK((kRuleBaseMask & kRuleMidMap) != 0);
}

// The map's size is not one of the choices a preset fixes: picking or recognizing one leaves it.
static void PresetsLeaveIt()
{
	CHECK_EQ(PresetRules(kRuleMidMap | kRuleLockDiplomacy), PresetRules(kRuleLockDiplomacy));
	CHECK_EQ(PresetRules(kRuleLockDiplomacy | kRuleCheats), kRuleLockDiplomacy | kRuleCheats);
}

int main()
{
	ReducesLarge();
	LeavesOthers();
	BlockBetweenBoth();
	KeepsModObjects();
	BlockOnce();
	BlockNeedsBoth();
	ShapeFillsTheGrid();
	ShapeKeepsItsPlace();
	BitIsFree();
	PresetsLeaveIt();
	return test::Summary("midmap");
}
