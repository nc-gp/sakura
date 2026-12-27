#define _USE_MATH_DEFINES
#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <regex>
#include <string>
#include <vector>

#include "pattern_scan.h"
#include "vector.h"
#include "config_ini.h"

namespace
{
	int g_failures = 0;
	int g_checks = 0;

	void ReportFailure(const std::string& message)
	{
		++g_failures;
		std::printf("[FAIL] %s\n", message.c_str());
	}

	void Check(bool condition, const std::string& message)
	{
		++g_checks;
		if (!condition)
			ReportFailure(message);
	}

	void CheckNear(float actual, float expected, float epsilon, const std::string& message)
	{
		++g_checks;
		if (!(std::fabs(actual - expected) <= epsilon))
		{
			char buf[256];
			std::snprintf(buf, sizeof(buf), "%s (actual %.6f, expected %.6f)", message.c_str(), actual, expected);
			ReportFailure(buf);
		}
	}

	std::string Trim(const std::string& value)
	{
		size_t begin = 0;
		while (begin < value.size() && (value[begin] == ' ' || value[begin] == '\t' || value[begin] == '\r' || value[begin] == '\n'))
			++begin;
		size_t end = value.size();
		while (end > begin && (value[end - 1] == ' ' || value[end - 1] == '\t' || value[end - 1] == '\r' || value[end - 1] == '\n'))
			--end;
		return value.substr(begin, end - begin);
	}

	int HexDigit(char c)
	{
		if (c >= '0' && c <= '9') return c - '0';
		if (c >= 'a' && c <= 'f') return c - 'a' + 10;
		if (c >= 'A' && c <= 'F') return c - 'A' + 10;
		return -1;
	}

	bool DecodeCppLiteral(const std::string& raw, std::vector<unsigned char>& out, std::string& error)
	{
		out.clear();
		for (size_t i = 0; i < raw.size(); ++i)
		{
			if (raw[i] != '\\')
			{
				out.push_back(static_cast<unsigned char>(raw[i]));
				continue;
			}

			if (++i >= raw.size())
			{
				error = "trailing backslash";
				return false;
			}

			const char escape = raw[i];
			if (escape == 'x')
			{
				int value = 0;
				int digits = 0;
				while (i + 1 < raw.size())
				{
					const int digit = HexDigit(raw[i + 1]);
					if (digit < 0)
						break;
					value = value * 16 + digit;
					++digits;
					++i;
				}
				if (digits == 0 || value > 0xFF)
				{
					error = "invalid hex escape";
					return false;
				}
				out.push_back(static_cast<unsigned char>(value));
			}
			else if (escape == 'n') out.push_back('\n');
			else if (escape == 'r') out.push_back('\r');
			else if (escape == 't') out.push_back('\t');
			else if (escape == '0') out.push_back(0);
			else if (escape == '\\' || escape == '"' || escape == '\'') out.push_back(static_cast<unsigned char>(escape));
			else
			{
				error = "unsupported escape";
				return false;
			}
		}
		return true;
	}

	struct PatternFixture
	{
		size_t line = 0;
		std::string label;
		std::string patternRaw;
		std::string maskRaw;
		std::vector<unsigned char> pattern;
		std::string mask;
	};

	bool LoadPatternFixtures(const std::filesystem::path& path, std::vector<PatternFixture>& fixtures, std::string& error)
	{
		std::ifstream in(path);
		if (!in.is_open())
		{
			error = "failed to open " + path.string();
			return false;
		}

		const std::regex decl(R"RE(PCHAR\s+(pattern\w*|mask\w*)\s*=\s*"((?:[^"\\]|\\.)*)"\s*;)RE");
		std::optional<PatternFixture> pending;
		std::string line;
		size_t lineNumber = 0;

		while (std::getline(in, line))
		{
			++lineNumber;
			const std::string trimmed = Trim(line);
			if (trimmed.empty() || trimmed.rfind("//", 0) == 0)
				continue;

			std::smatch match;
			if (!std::regex_search(line, match, decl))
				continue;

			const std::string name = match[1].str();
			const std::string literal = match[2].str();

			if (name.rfind("pattern", 0) == 0)
			{
				if (pending.has_value())
				{
					error = "unpaired pattern assignment before line " + std::to_string(lineNumber);
					return false;
				}
				PatternFixture fixture;
				fixture.line = lineNumber;
				fixture.label = name;
				fixture.patternRaw = literal;
				pending = fixture;
			}
			else if (name.rfind("mask", 0) == 0)
			{
				if (!pending.has_value())
				{
					error = "mask assignment without pattern at line " + std::to_string(lineNumber);
					return false;
				}

				PatternFixture fixture = *pending;
				pending.reset();
				fixture.maskRaw = literal;

				std::vector<unsigned char> maskBytes;
				std::string decodeError;
				if (!DecodeCppLiteral(fixture.patternRaw, fixture.pattern, decodeError))
				{
					error = "line " + std::to_string(fixture.line) + " " + fixture.label + ": " + decodeError;
					return false;
				}
				if (!DecodeCppLiteral(fixture.maskRaw, maskBytes, decodeError))
				{
					error = "line " + std::to_string(lineNumber) + " mask: " + decodeError;
					return false;
				}
				fixture.mask.assign(maskBytes.begin(), maskBytes.end());

				bool validMask = !fixture.mask.empty();
				for (char c : fixture.mask)
				{
					if (c != 'x' && c != '?')
						validMask = false;
				}
				if (!validMask)
				{
					error = "line " + std::to_string(lineNumber) + ": mask contains characters other than 'x'/'?'";
					return false;
				}
				if (fixture.pattern.size() != fixture.mask.size())
				{
					error = "line " + std::to_string(fixture.line) + " " + fixture.label +
						": pattern bytes " + std::to_string(fixture.pattern.size()) +
						" != mask length " + std::to_string(fixture.mask.size());
					return false;
				}

				fixtures.push_back(std::move(fixture));
			}
		}

		if (pending.has_value())
		{
			error = "unpaired pattern assignment at line " + std::to_string(pending->line);
			return false;
		}
		if (fixtures.empty())
		{
			error = "no pattern/mask fixtures found in " + path.string();
			return false;
		}
		return true;
	}

	void FillJunk(std::vector<unsigned char>& buffer)
	{
		for (size_t i = 0; i < buffer.size(); ++i)
			buffer[i] = static_cast<unsigned char>(0xA5 ^ ((i * 73u + 19u) & 0xFFu));
	}

	unsigned char DecoyByte(size_t index)
	{
		return static_cast<unsigned char>(0x5A ^ ((index * 37u + 11u) & 0xFFu));
	}

	void TestFindPatternWithMask()
	{
		// Pattern contains embedded NUL fixed bytes; the mask length is authoritative.
		char pattern[] = "\x55\x8B\xEC\x83\xEC\x10\xA1\xFF\xFF\xFF\xFF\x56\x33\xF6\x3B\xC6\x0F\x85\xFF\xFF\xFF\xFF";
		char mask[] = "xxxxxxx????xxxxxxx????";

		std::vector<unsigned char> buffer(128);
		FillJunk(buffer);
		const size_t offset = 24;

		// Decoy matches only the prefix before the first NUL; it must not be returned.
		const unsigned char decoy[] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0xA1, 0x11, 0x22, 0x33, 0x44 };
		std::memcpy(buffer.data() + 8, decoy, sizeof(decoy));

		for (size_t i = 0; i < 22; ++i)
		{
			if (mask[i] == 'x')
				buffer[offset + i] = static_cast<unsigned char>(pattern[i]);
			else
				buffer[offset + i] = DecoyByte(i);
		}

		const DWORD begin = reinterpret_cast<DWORD>(buffer.data());
		const DWORD end = begin + static_cast<DWORD>(buffer.size());

		const DWORD found = Sakura::PatternScan::FindPattern(pattern, mask, begin, end, 0);
		Check(found == begin + offset, "FindPattern(mask) should find embedded-NUL pattern at full offset");
		Check(Sakura::PatternScan::FindPattern(pattern, mask, begin, end, 5) == begin + offset + 5, "FindPattern(mask) must add result offset");
		Check(Sakura::PatternScan::FindPattern(pattern, mask, begin + 40, end, 0) == 0, "FindPattern(mask) should return 0 when not found");

		buffer[offset + 3] ^= 0xFF;
		Check(Sakura::PatternScan::FindPattern(pattern, mask, begin, end, 0) == 0, "FindPattern(mask) must reject a fixed-byte mismatch");
	}

	void TestFindPatternExact()
	{
		std::vector<unsigned char> buffer(96);
		FillJunk(buffer);
		char needle[] = "ScreenFade";
		std::memcpy(buffer.data() + 17, needle, sizeof(needle) - 1);

		const DWORD begin = reinterpret_cast<DWORD>(buffer.data());
		const DWORD end = begin + static_cast<DWORD>(buffer.size());

		Check(Sakura::PatternScan::FindPattern(needle, begin, end, 0) == begin + 17, "FindPattern(exact) should find string");
		Check(Sakura::PatternScan::FindPattern(needle, begin, end, 3) == begin + 20, "FindPattern(exact) should add result offset");
		Check(Sakura::PatternScan::FindPattern(needle, end, begin, 0) == begin + 17, "FindPattern(exact) should accept reversed range");
		char missing[] = "missing-needle";
		Check(Sakura::PatternScan::FindPattern(missing, begin, end, 0) == 0, "FindPattern(exact) should return 0 when not found");
	}

	void TestAbsolute()
	{
		unsigned char buffer[8] = {};
		const DWORD addr = reinterpret_cast<DWORD>(buffer);
		const int32_t positive = 0x123456;
		std::memcpy(buffer, &positive, sizeof(positive));
		Check(Sakura::PatternScan::Absolute(addr) == addr + 4u + static_cast<DWORD>(positive), "Absolute should add rel32 and 4");

		const int32_t negative = -0x40;
		std::memcpy(buffer, &negative, sizeof(negative));
		Check(Sakura::PatternScan::Absolute(addr) == addr + 4u + static_cast<DWORD>(negative), "Absolute should handle negative rel32");
	}

	void TestFindReference()
	{
		std::vector<unsigned char> buffer(96);
		FillJunk(buffer);
		const DWORD begin = reinterpret_cast<DWORD>(buffer.data());
		const DWORD end = begin + static_cast<DWORD>(buffer.size());
		const DWORD target = 0x12345678u;

		auto writeReference = [&](size_t at, DWORD address)
		{
			buffer[at] = 0x68;
			std::memcpy(buffer.data() + at + 1, &address, sizeof(address));
		};

		// Same first three address bytes but different last byte: not a reference.
		writeReference(8, target ^ 0x01000000u);
		writeReference(24, target);

		Check(Sakura::PatternScan::FindReference(begin, end, target) == begin + 24, "FindReference must compare all 5 bytes of push imm32");
		Check(Sakura::PatternScan::FindReference(begin, end, 0xDEADBEEFu) == 0, "FindReference should return 0 when not found");
	}

	void TestCompareHelper()
	{
		const UCHAR memory[] = { 0x11, 0x22, 0x33, 0x44 };
		const UCHAR patternWildcard[] = { 0x11, 0xFF, 0x33, 0x44 };
		const UCHAR patternMismatch[] = { 0x11, 0x22, 0x33, 0x45 };
		Check(Sakura::PatternScan::CompareMemory(memory, patternWildcard, 4) == TRUE, "CompareMemory should honor 0xFF wildcard");
		Check(Sakura::PatternScan::CompareMemory(memory, patternMismatch, 4) == FALSE, "CompareMemory should reject mismatches");
	}

	void TestVectorMath()
	{
		Vector distance(3.0f, 4.0f, 0.0f);
		CheckNear(distance.Length(), 5.0f, 0.0001f, "Vector::Length");
		CheckNear(distance.Length2D(), 5.0f, 0.0001f, "Vector::Length2D");

		Vector normalized(3.0f, 4.0f, 0.0f);
		CheckNear(normalized.Normalize(), 5.0f, 0.0001f, "Vector::Normalize return length");
		CheckNear(normalized.Length(), 1.0f, 0.0001f, "Vector::Normalize should produce unit length");

		Vector xAxis(1.0f, 0.0f, 0.0f);
		Vector yAxis(0.0f, 1.0f, 0.0f);
		CheckNear(xAxis.AngleBetween(yAxis), 90.0f, 0.01f, "Vector::AngleBetween should return degrees");

		Vector a(1.0f, 2.0f, 3.0f);
		Vector b(4.0f, 5.0f, 6.0f);
		Vector sum = a + b;
		CheckNear(sum.x, 5.0f, 0.0001f, "Vector::operator+ x");
		CheckNear(sum.y, 7.0f, 0.0001f, "Vector::operator+ y");
		CheckNear(sum.z, 9.0f, 0.0001f, "Vector::operator+ z");

		Vector2D v2(3.0f, 4.0f);
		CheckNear(v2.Length(), 5.0f, 0.0001f, "Vector2D::Length");
	}

	std::filesystem::path FindOffsetSource(int argc, char** argv)
	{
		if (argc > 1)
			return argv[1];

		std::vector<std::filesystem::path> candidates;
		const std::filesystem::path sourceFile(__FILE__);
		candidates.push_back(sourceFile.parent_path() / ".." / "sakura" / "source" / "offsets" / "offset.cpp");
		candidates.push_back(std::filesystem::current_path() / "sakura" / "source" / "offsets" / "offset.cpp");
		candidates.push_back(std::filesystem::current_path() / ".." / "sakura" / "source" / "offsets" / "offset.cpp");

		for (const auto& candidate : candidates)
		{
			if (std::filesystem::exists(candidate))
				return candidate;
		}
		return {};
	}

	void TestConfiguredPatternFixtures(const std::filesystem::path& sourcePath)
	{
		std::vector<PatternFixture> fixtures;
		std::string error;
		if (!LoadPatternFixtures(sourcePath, fixtures, error))
		{
			ReportFailure("pattern fixtures: " + error);
			return;
		}

		std::printf("[info] validating %zu configured pattern/mask pairs from %s\n", fixtures.size(), sourcePath.string().c_str());
		Check(fixtures.size() >= 8, "expected at least 8 pattern/mask fixtures in offset.cpp");

		for (const PatternFixture& fixture : fixtures)
		{
			std::vector<char> patternStorage;
			patternStorage.reserve(fixture.pattern.size() + 1);
			for (unsigned char byte : fixture.pattern)
				patternStorage.push_back(static_cast<char>(byte));
			patternStorage.push_back('\0');

			std::string maskStorage = fixture.mask;
			std::vector<unsigned char> buffer(64 + fixture.pattern.size() + 32);
			FillJunk(buffer);
			const size_t startOffset = 32;

			for (size_t i = 0; i < fixture.pattern.size(); ++i)
			{
				if (fixture.mask[i] == 'x')
					buffer[startOffset + i] = fixture.pattern[i];
				else
					buffer[startOffset + i] = DecoyByte(i);
			}

			const DWORD begin = reinterpret_cast<DWORD>(buffer.data());
			const DWORD end = begin + static_cast<DWORD>(buffer.size());
			const DWORD found = Sakura::PatternScan::FindPattern(
				patternStorage.data(), maskStorage.data(), begin, end, 0);

			const std::string label = "line " + std::to_string(fixture.line) + " " + fixture.label;
			Check(found == begin + startOffset, "configured pattern did not match synthetic fixture: " + label);

			// Flip the first fixed byte and ensure the fixture no longer matches.
			for (size_t i = 0; i < fixture.pattern.size(); ++i)
			{
				if (fixture.mask[i] == 'x')
				{
					buffer[startOffset + i] ^= 0xFF;
					const DWORD mismatch = Sakura::PatternScan::FindPattern(
						patternStorage.data(), maskStorage.data(), begin, end, 0);
					Check(mismatch == 0, "configured pattern matched after fixed-byte mutation: " + label);
					break;
				}
			}
		}
	}
}


	void TestConfigIniParsingAndMigration()
	{
		using namespace Sakura::Config::Ini;

		Check(TrimAscii(" \t\r\n value \t\r\n ") == "value", "TrimAscii trims surrounding whitespace");
		Check(TrimAscii("   \t\r\n") == "", "TrimAscii trims whitespace-only text");
		Check(ToLowerAscii("Rage_FOV[1]") == "rage_fov[1]", "ToLowerAscii lowercases ASCII keys");

		float value = 0.0f;
		Check(ParseFloatValue(" 12.5 ", value) && std::fabs(value - 12.5f) < 0.0001f, "ParseFloatValue parses decimal with whitespace");
		Check(ParseFloatValue("-3.25", value) && std::fabs(value + 3.25f) < 0.0001f, "ParseFloatValue parses negative decimal");
		Check(ParseFloatValue("1e3", value) && std::fabs(value - 1000.0f) < 0.0001f, "ParseFloatValue parses scientific notation");
		Check(!ParseFloatValue("", value), "ParseFloatValue rejects empty text");
		Check(!ParseFloatValue("abc", value), "ParseFloatValue rejects non-numeric text");
		Check(!ParseFloatValue("12abc", value), "ParseFloatValue rejects trailing junk");
		Check(!ParseFloatValue("nan", value), "ParseFloatValue rejects NaN");
		Check(!ParseFloatValue("inf", value), "ParseFloatValue rejects Infinity");

		Check(IsRemovedCvar("kz_bgs"), "IsRemovedCvar recognizes removed legacy key");
		Check(IsRemovedCvar("legit[3].flash_check"), "IsRemovedCvar recognizes removed per-weapon flashcheck key");
		Check(IsRemovedCvar("legit[3].flash_check_percentage"), "IsRemovedCvar recognizes removed per-weapon flashcheck percentage key");
		Check(!IsRemovedCvar("legit[3].active"), "IsRemovedCvar keeps current per-weapon key");
		Check(!IsRemovedCvar("visual_bullet_trace"), "IsRemovedCvar keeps current visual key");

		float combo[4] = { 0.4705f, 0.4705f, 0.4705f, 0.5f };
		float slider[4] = { 0.0745f, 0.0862f, 0.1019f, 0.5f };
		MigrateLegacyMenuColors(0, combo, slider);
		CheckNear(combo[0], 0.125f, 0.0001f, "legacy combo color red migrated");
		CheckNear(combo[1], 0.098f, 0.0001f, "legacy combo color green migrated");
		CheckNear(combo[2], 0.149f, 0.0001f, "legacy combo color blue migrated");
		CheckNear(combo[3], 1.0f, 0.0001f, "legacy combo color alpha migrated");
		CheckNear(slider[0], 0.290f, 0.0001f, "legacy slider color red migrated");
		CheckNear(slider[1], 0.239f, 0.0001f, "legacy slider color green migrated");
		CheckNear(slider[2], 0.322f, 0.0001f, "legacy slider color blue migrated");
		CheckNear(slider[3], 1.0f, 0.0001f, "legacy slider color alpha migrated");

		float currentCombo[4] = { 0.4705f, 0.4705f, 0.4705f, 0.5f };
		float currentSlider[4] = { 0.0745f, 0.0862f, 0.1019f, 0.5f };
		MigrateLegacyMenuColors(kConfigVersion, currentCombo, currentSlider);
		CheckNear(currentCombo[0], 0.4705f, 0.0001f, "current config version keeps combo colors");
		CheckNear(currentSlider[0], 0.0745f, 0.0001f, "current config version keeps slider colors");

		float customCombo[4] = { 0.2f, 0.3f, 0.4f, 0.5f };
		float customSlider[4] = { 0.1f, 0.2f, 0.3f, 0.5f };
		MigrateLegacyMenuColors(0, customCombo, customSlider);
		CheckNear(customCombo[0], 0.2f, 0.0001f, "custom legacy combo colors are not overwritten");
		CheckNear(customSlider[0], 0.1f, 0.0001f, "custom legacy slider colors are not overwritten");

		float legacyBg[4] = { 0.2f, 0.2f, 0.2f, 0.5f };
		float legacyTime[4] = { 1.0f, 1.0f, 1.0f, 0.5f };
		float legacyText[4] = { 1.0f, 1.0f, 1.0f, 0.5f };
		MigrateLegacyNotificationColors(1, legacyBg, legacyTime, legacyText);
		CheckNear(legacyBg[0], 0.11f, 0.0001f, "legacy notification background migrated");
		CheckNear(legacyTime[0], 0.97f, 0.0001f, "legacy notification time color migrated");
		CheckNear(legacyText[0], 0.95f, 0.0001f, "legacy notification text color migrated");

		float currentBg[4] = { 0.2f, 0.2f, 0.2f, 0.5f };
		float currentTime[4] = { 1.0f, 1.0f, 1.0f, 0.5f };
		float currentText[4] = { 1.0f, 1.0f, 1.0f, 0.5f };
		MigrateLegacyNotificationColors(kConfigVersion, currentBg, currentTime, currentText);
		CheckNear(currentBg[0], 0.2f, 0.0001f, "current config version keeps notification background");
		CheckNear(currentTime[0], 1.0f, 0.0001f, "current config version keeps notification time color");
	}

	void TestConfigIniRoundTripAndRename()
	{
		using namespace Sakura::Config::Ini;
		namespace fs = std::filesystem;

		const fs::path path = fs::temp_directory_path() /
			("sakura_config_ini_test_" + std::to_string(GetCurrentProcessId()) + ".ini");
		std::error_code ec;
		fs::remove(path, ec);

		{
			std::ofstream ofs(path);
			ofs << "[" << kConfigSection << "]\n";
			ofs << kVersionKey << "=" << kConfigVersion << "\n\n";
			ofs << "[" << kCvarSection << "]\n";
			ofs << "rage_fov=45.5\n";
			ofs << "legit_autoscope=1\n";
			ofs << "rage_missed_shot_alert=1\n";
			ofs << "  Spaced_Key = 2.25  \n";
			ofs << "duplicate=1\nduplicate=2\n";
			ofs << "no_equals_line\n";
			ofs << "=empty_key\n";
			ofs << "   =space_key\n";
			ofs << "legit[3].active=1\n";
			ofs << "legit[3].flash_check=1\n";
			ofs << "kz_bgs=1\n";
			ofs << "\n[" << "OTHER" << "]\nother_key=9\n";
		}

		Check(fs::exists(path), "temporary config file was created");
		Check(GetPrivateProfileIntA(kConfigSection, kVersionKey, 0, path.string().c_str()) == kConfigVersion,
			"config version header round-trips through the INI reader");

		const std::unordered_map<std::string, std::string> values = ReadCvarValues(path.string());
		Check(values.size() == 8, "ReadCvarValues loads exactly the valid [CVAR] entries");
		Check(values.find("rage_fov") != values.end() && values.at("rage_fov") == "45.5", "ReadCvarValues keeps numeric values");
		Check(values.find("legit_autoscope") != values.end() && values.at("legit_autoscope") == "1", "ReadCvarValues keeps legacy rename source");
		Check(values.find("spaced_key") != values.end() && values.at("spaced_key") == "2.25", "ReadCvarValues trims and lowercases keys/values");
		Check(values.find("duplicate") != values.end() && values.at("duplicate") == "2", "ReadCvarValues keeps the last duplicate key");
		Check(values.find("legit[3].active") != values.end(), "ReadCvarValues keeps bracketed keys");
		Check(values.find("other_key") == values.end(), "ReadCvarValues ignores entries from other sections");
		Check(values.find("") == values.end() && values.find("no_equals_line") == values.end(),
			"ReadCvarValues ignores malformed lines and empty keys");

		float fov = 0.0f;
		const auto fovIt = values.find("rage_fov");
		Check(fovIt != values.end() && ParseFloatValue(fovIt->second, fov) && std::fabs(fov - 45.5f) < 0.0001f,
			"config value parses back to the original float");

		std::string rawValue;
		const CvarRename* renamedBy = nullptr;
		Check(ResolveCvarValue(values, "rage_fov", rawValue, renamedBy) && rawValue == "45.5" && renamedBy == nullptr,
			"ResolveCvarValue reads direct keys");
		Check(ResolveCvarValue(values, "legit_fastzoom", rawValue, renamedBy) && rawValue == "1" &&
			renamedBy != nullptr && std::string(renamedBy->oldName) == "legit_autoscope" &&
			std::string(renamedBy->newName) == "legit_fastzoom",
			"ResolveCvarValue migrates renamed legacy keys");
		Check(ResolveCvarValue(values, "notifications_missed_shot_spread", rawValue, renamedBy) && rawValue == "1" &&
			renamedBy != nullptr && std::string(renamedBy->oldName) == "rage_missed_shot_alert" &&
			std::string(renamedBy->newName) == "notifications_missed_shot_spread",
			"ResolveCvarValue migrates the moved missed-shot alert key");
		Check(!ResolveCvarValue(values, "missing_key", rawValue, renamedBy) && renamedBy == nullptr,
			"ResolveCvarValue reports missing keys");

		std::unordered_map<std::string, std::string> both = values;
		both["legit_fastzoom"] = "2";
		Check(ResolveCvarValue(both, "legit_fastzoom", rawValue, renamedBy) && rawValue == "2" && renamedBy == nullptr,
			"ResolveCvarValue prefers a direct current key over the legacy rename source");

		fs::remove(path, ec);
	}

int main(int argc, char** argv)
{
	static_assert(sizeof(void*) == 4, "offset tests must be built as 32-bit (x86)");

	std::printf("[test] PatternScan helpers\n");
	TestFindPatternWithMask();
	TestFindPatternExact();
	TestAbsolute();
	TestFindReference();
	TestCompareHelper();

	std::printf("[test] Vector math\n");
	TestVectorMath();

	std::printf("[test] Config INI helpers and migration\n");
	TestConfigIniParsingAndMigration();
	TestConfigIniRoundTripAndRename();

	std::printf("[test] Configured pattern fixtures\n");
	const std::filesystem::path sourcePath = FindOffsetSource(argc, argv);
	if (sourcePath.empty())
	{
		ReportFailure("could not locate sakura/source/offsets/offset.cpp; pass it as the first argument");
	}
	else
	{
		TestConfiguredPatternFixtures(sourcePath);
	}

	if (g_failures != 0)
	{
		std::printf("\n%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}

	std::printf("\nAll %d checks passed\n", g_checks);
	return 0;
}
