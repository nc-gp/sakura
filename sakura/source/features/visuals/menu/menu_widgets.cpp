#include "../../../client.h"

#include <cstdio>
#include <cstring>
#include <cctype>
#include <algorithm>

extern char* KeyEventChar(int Key);

namespace
{
	const float kRowContentH = 38.0f;
	constexpr float kInlineSwatchSize = 20.0f;
	constexpr float kInlineSwatchGap = 3.0f;
	constexpr float kInlineKeyHeight = 18.0f;
	constexpr float kInlineKeyGap = 3.0f;
	constexpr float kInlineSectionGap = 8.0f;
	constexpr float kInlineReserveGap = 10.0f;

	ImFont* RowFont()
	{
		ImFont* f = Sakura::Menu::Fonts::titleTabFont;
		return f ? f : ImGui::GetFont();
	}

	ImFont* SmallFont()
	{
		ImFont* f = Sakura::Menu::Fonts::defaultFont;
		return f ? f : RowFont();
	}

	float FontSizeOf(ImFont* f)
	{
		return f ? f->FontSize : ImGui::GetFontSize();
	}

	ImVec2 MeasureText(ImFont* font, const char* text)
	{
		if (!font || !text)
			return ImVec2(0, 0);
		return font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text);
	}

	ImVec2 MeasureSmall(const char* text)
	{
		return MeasureText(SmallFont(), text);
	}

	ImU32 AlphaColor(const ImVec4& c, float alpha)
	{
		return ImGui::GetColorU32(ImVec4(c.x, c.y, c.z, c.w * alpha));
	}

	ImVec4 ThemedColor(const float* color, float alpha)
	{
		return ImVec4(color[0], color[1], color[2], alpha);
	}

	void DrawClippedText(ImDrawList* dl, ImFont* font, const ImVec2& pos, float max_w, ImU32 col, const char* text)
	{
		if (!text || !text[0] || max_w <= 1.0f)
			return;
		dl->PushClipRect(ImVec2(pos.x, pos.y - 2.0f), ImVec2(pos.x + max_w, pos.y + font->FontSize + 4.0f), true);
		dl->AddText(font, font->FontSize, pos, col, text);
		dl->PopClipRect();
	}

	size_t FindCaseInsensitive(const std::string& haystack, const char* needle, const size_t needle_len)
	{
		if (!needle || needle_len == 0 || haystack.size() < needle_len)
			return std::string::npos;

		for (size_t i = 0; i + needle_len <= haystack.size(); ++i)
		{
			size_t j = 0;
			for (; j < needle_len; ++j)
			{
				if (std::tolower((unsigned char)haystack[i + j]) != std::tolower((unsigned char)needle[j]))
					break;
			}
			if (j == needle_len)
				return i;
		}
		return std::string::npos;
	}

	void DrawLabelText(ImDrawList* dl, float x, float ly, float avail_w, ImFont* rf, float rfs, const char* label, const char* match)
	{
		if (!label)
			label = "";
		ImVec2 label_sz = rf->CalcTextSizeA(rfs, FLT_MAX, 0.0f, label);
		ImU32 text_col = Sakura::Menu::Ui::TextColor();

		if (label_sz.x > avail_w)
		{
			ImGui::RenderTextEllipsis(dl, ImVec2(x, ly), ImVec2(x + avail_w, ly + label_sz.y), x + avail_w, x + avail_w, label, nullptr, &label_sz);
			return;
		}

		if (!match || !match[0])
		{
			dl->AddText(rf, rfs, ImVec2(x, ly), text_col, label);
			return;
		}

		std::string label_str(label);
		size_t match_len = strlen(match);
		size_t pos = FindCaseInsensitive(label_str, match, match_len);
		if (pos == std::string::npos)
		{
			dl->AddText(rf, rfs, ImVec2(x, ly), text_col, label);
			return;
		}

		std::string before = label_str.substr(0, pos);
		std::string found = label_str.substr(pos, match_len);
		std::string after = label_str.substr(pos + found.size());
		float cx = x;
		if (!before.empty())
		{
			dl->AddText(rf, rfs, ImVec2(cx, ly), text_col, before.c_str());
			cx += rf->CalcTextSizeA(rfs, FLT_MAX, 0.0f, before.c_str()).x;
		}
		if (!found.empty())
		{
			dl->AddText(rf, rfs, ImVec2(cx, ly), Sakura::Menu::Ui::AccentColor(), found.c_str());
			cx += rf->CalcTextSizeA(rfs, FLT_MAX, 0.0f, found.c_str()).x;
		}
		if (!after.empty())
			dl->AddText(rf, rfs, ImVec2(cx, ly), text_col, after.c_str());
	}

	void DrawLabelAndNote(ImDrawList* dl, float x, float center_y, float avail_w, const char* label, const char* note, const char* match = nullptr)
	{
		if (!label)
			label = "";
		ImFont* rf = RowFont();
		ImFont* sf = SmallFont();
		float rfs = FontSizeOf(rf);
		float sfs = FontSizeOf(sf);
		ImVec2 label_sz = rf->CalcTextSizeA(rfs, FLT_MAX, 0.0f, label);
		ImU32 note_col = Sakura::Menu::Ui::MutedColor();
		float ly = center_y - label_sz.y * 0.5f;

		if (!note || !note[0])
		{
			DrawLabelText(dl, x, ly, avail_w, rf, rfs, label, match);
			return;
		}

		ImVec2 note_sz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, note);
		const float note_gap = 8.0f;
		const float badge_pad_x = 6.0f;
		const float badge_h = 18.0f;
		float badge_w = note_sz.x + badge_pad_x * 2.0f;
		float label_max = ImMax(20.0f, avail_w - badge_w - note_gap);
		float label_used = ImMin(label_sz.x, label_max);
		DrawLabelText(dl, x, ly, label_max, rf, rfs, label, match);

		float nx = x + label_used + note_gap;
		float note_avail = x + avail_w - nx;
		if (note_avail >= badge_w - 0.5f)
		{
			const float badge_y = center_y - badge_h * 0.5f;
			dl->AddRectFilled(ImVec2(nx, badge_y), ImVec2(nx + badge_w, badge_y + badge_h),
				ImGui::GetColorU32(ThemedColor(cvar.visual_menu_color_widgets, 1.0f)), badge_h * 0.5f);
			dl->AddText(sf, sfs, ImVec2(nx + badge_pad_x, center_y - note_sz.y * 0.5f + 0.5f), note_col, note);
		}
	}

	std::string ComboValueText(const Sakura::Menu::Ui::Item& item)
	{
		int idx = (int)(*item.value + 0.5f);
		if (idx < 0 || idx >= (int)item.options.size())
			idx = 0;
		return item.options.empty() ? std::string() : item.options[idx];
	}

	std::string KeybindValueText(const Sakura::Menu::Ui::Item& item, ImU32* color)
	{
		float key = *item.key;
		if (item.menu_key)
		{
			if (key == -1.0f)
			{
				*color = Sakura::Menu::Ui::AccentColor();
				return "Press a key";
			}
			*color = Sakura::Menu::Ui::MutedColor();
			return KeyEventChar((int)key);
		}
		if (key == -1.0f)
		{
			*color = Sakura::Menu::Ui::MutedColor();
			return "Not set";
		}
		if (key == -2.0f)
		{
			*color = Sakura::Menu::Ui::AccentColor();
			return "Press a key";
		}
		*color = Sakura::Menu::Ui::MutedColor();
		return KeyEventChar((int)key);
	}

	void DrawArrow(ImDrawList* dl, float cx, float cy, float size, bool down, ImU32 col)
	{
		if (down)
			dl->AddTriangleFilled(ImVec2(cx - size, cy - size * 0.45f), ImVec2(cx + size, cy - size * 0.45f), ImVec2(cx, cy + size * 0.65f), col);
		else
			dl->AddTriangleFilled(ImVec2(cx - size, cy + size * 0.45f), ImVec2(cx + size, cy + size * 0.45f), ImVec2(cx, cy - size * 0.65f), col);
	}

	void DrawChevron(ImDrawList* dl, float cx, float cy, float size, ImU32 col, float thickness)
	{
		dl->AddLine(ImVec2(cx - size * 0.35f, cy - size), ImVec2(cx + size * 0.45f, cy), col, thickness);
		dl->AddLine(ImVec2(cx + size * 0.45f, cy), ImVec2(cx - size * 0.35f, cy + size), col, thickness);
	}

	float AnimApproach(float current, float target, float speed)
	{
		const float dt = ImMin(ImGui::GetIO().DeltaTime, 0.05f);
		const float k = 1.0f - expf(-speed * dt);
		float v = current + (target - current) * k;
		if (fabsf(target - v) < 0.0005f)
			v = target;
		return v;
	}

	float EaseOutCubic(float t)
	{
		t = ImClamp(t, 0.0f, 1.0f);
		const float u = 1.0f - t;
		return 1.0f - u * u * u;
	}

	std::map<ImGuiID, float>& RowHoverMap()
	{
		static std::map<ImGuiID, float> m;
		return m;
	}

	float RowHoverAnim(ImGuiID id, bool hovered)
	{
		float& v = RowHoverMap()[id];
		v = AnimApproach(v, hovered ? 1.0f : 0.0f, 16.0f);
		return v;
	}

	std::map<ImGuiID, float>& ButtonPressMap()
	{
		static std::map<ImGuiID, float> m;
		return m;
	}

	struct ToggleAnimState
	{
		float value = 0.0f;
		float hover = 0.0f;
	};

	std::map<const void*, ToggleAnimState>& ToggleAnimMap()
	{
		static std::map<const void*, ToggleAnimState> m;
		return m;
	}

	std::map<const void*, float>& SliderAnimMap()
	{
		static std::map<const void*, float> m;
		return m;
	}

	std::map<ImGuiID, float>& SummaryAnimMap()
	{
		static std::map<ImGuiID, float> m;
		return m;
	}

	void DrawRotatedArrow(ImDrawList* dl, float cx, float cy, float size, float angle, ImU32 col)
	{
		const float s = sinf(angle), c = cosf(angle);
		auto rot = [&](float x, float y) { return ImVec2(cx + x * c - y * s, cy + x * s + y * c); };
		ImVec2 a = rot(-size, -size * 0.45f);
		ImVec2 b = rot(size, -size * 0.45f);
		ImVec2 d = rot(0.0f, size * 0.65f);
		dl->AddTriangleFilled(a, b, d, col);
	}
}

float Sakura::Menu::Ui::CurrentAlpha()
{
	return ImClamp(Sakura::Menu::currentAlphaFade / 255.0f, 0.0f, 1.0f);
}

ImU32 Sakura::Menu::Ui::AccentColor(float alpha)
{
	ImVec4 c = (ImVec4)Sakura::Menu::GetMenuColor(alpha);
	c.w = alpha;
	return ImGui::GetColorU32(c);
}

ImU32 Sakura::Menu::Ui::TextColor(float alpha)
{
	return ImGui::GetColorU32(ImVec4(0.953f, 0.918f, 0.941f, alpha));
}

ImU32 Sakura::Menu::Ui::MutedColor(float alpha)
{
	return ImGui::GetColorU32(ImVec4(0.659f, 0.596f, 0.651f, alpha));
}

ImU32 Sakura::Menu::Ui::RowLineColor(float alpha)
{
	return ImGui::GetColorU32(ImVec4(0.169f, 0.133f, 0.192f, alpha));
}

ImU32 Sakura::Menu::Ui::BorderColor(float alpha)
{
	return ImGui::GetColorU32(ImVec4(0.204f, 0.165f, 0.231f, alpha));
}

float Sakura::Menu::Ui::RowHeight()
{
	return 39.0f;
}

float Sakura::Menu::Ui::HeadingHeight()
{
	return 22.0f;
}

// ---------------------------------------------------------------------------
// Collector
// ---------------------------------------------------------------------------

namespace
{
	std::vector<Sakura::Menu::Ui::Item> g_items;
}

void Sakura::Menu::Ui::BeginPage()
{
	g_items.clear();
}

const std::vector<Sakura::Menu::Ui::Item>& Sakura::Menu::Ui::Items()
{
	return g_items;
}

namespace
{
	template <typename T>
	void PushItem(T&& item)
	{
		g_items.push_back(std::forward<T>(item));
	}

	void SetInlineColors(Sakura::Menu::Ui::Item& item, std::initializer_list<Sakura::Menu::ColorSlot> colors)
	{
		item.colors.reserve(colors.size());
		for (const Sakura::Menu::ColorSlot& slot : colors)
		{
			if (slot.color)
				item.colors.push_back(slot);
		}
	}

	void SetInlineKeys(Sakura::Menu::Ui::Item& item, std::initializer_list<Sakura::Menu::KeySlot> keys)
	{
		item.keys.reserve(keys.size());
		for (const Sakura::Menu::KeySlot& slot : keys)
		{
			if (slot.key)
				item.keys.push_back(slot);
		}
	}
}

void Sakura::Menu::Ui::Checkbox(const char* label, float* v, std::initializer_list<ColorSlot> colors, std::initializer_list<KeySlot> keys)
{
	Item item;
	item.type = ItemType::Toggle;
	item.label = label ? label : "";
	item.value = v;
	SetInlineColors(item, colors);
	SetInlineKeys(item, keys);
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format, std::initializer_list<ColorSlot> colors)
{
	Item item;
	item.type = ItemType::Slider;
	item.label = label ? label : "";
	item.value = v;
	item.min_value = v_min;
	item.max_value = v_max;
	item.format = format ? format : "%.0f";
	SetInlineColors(item, colors);
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::Combo(const char* label, float* current_item, const char* items_separated_by_zeros, std::initializer_list<ColorSlot> colors)
{
	Item item;
	item.type = ItemType::Combo;
	item.label = label ? label : "";
	item.value = current_item;
	SetInlineColors(item, colors);
	if (items_separated_by_zeros)
	{
		const char* p = items_separated_by_zeros;
		while (*p)
		{
			std::string option(p);
			item.options.push_back(option);
			p += option.size() + 1;
		}
	}
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::Button(const char* label, std::function<void()> onClick)
{
	Item item;
	item.type = ItemType::Button;
	item.label = label ? label : "";
	item.action = std::move(onClick);
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::Keybind(const char* label, float* key, bool menu_key)
{
	Item item;
	item.type = ItemType::Keybind;
	item.label = label ? label : "";
	item.key = key;
	item.menu_key = menu_key;
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::Color(const char* label, float* color, float* rainbow, std::function<void()> onChanged)
{
	Item item;
	item.type = ItemType::Color;
	item.label = label ? label : "";
	item.value = color;
	item.rainbow = rainbow;
	item.on_changed = std::move(onChanged);
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::Input(const char* label, char* buf, size_t size, const char* hint)
{
	Item item;
	item.type = ItemType::Input;
	item.label = label ? label : "";
	item.input_buf = buf;
	item.input_size = size;
	item.hint = hint ? hint : "";
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::Custom(std::function<void(const ImVec2& pos, float width)> draw, float height)
{
	Item item;
	item.type = ItemType::Custom;
	item.custom_draw = std::move(draw);
	item.height = height;
	PushItem(std::move(item));
}

void Sakura::Menu::Ui::Heading(const char* title)
{
	Item item;
	item.type = ItemType::Heading;
	item.label = title ? title : "";
	PushItem(std::move(item));
}

// ---------------------------------------------------------------------------
// Collector wrappers used by the tab sources
// ---------------------------------------------------------------------------

bool Sakura::Menu::Widgets::Checkbox(const char* label, float* v, std::initializer_list<ColorSlot> colors, std::initializer_list<KeySlot> keys)
{
	Sakura::Menu::Ui::Checkbox(label, v, colors, keys);
	return false;
}

bool Sakura::Menu::Widgets::SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format, std::initializer_list<ColorSlot> colors)
{
	Sakura::Menu::Ui::SliderFloat(label, v, v_min, v_max, format, colors);
	return false;
}

bool Sakura::Menu::Widgets::SliderInt(const char*, int*, int, int, const char*)
{
	return false;
}

bool Sakura::Menu::Widgets::Combo(const char* label, float* current_item, const char* items_separated_by_zeros, int)
{
	Sakura::Menu::Ui::Combo(label, current_item, items_separated_by_zeros);
	return false;
}

bool Sakura::Menu::Widgets::Combo(const char* label, float* current_item, const char* items_separated_by_zeros, std::initializer_list<ColorSlot> colors)
{
	Sakura::Menu::Ui::Combo(label, current_item, items_separated_by_zeros, colors);
	return false;
}

bool Sakura::Menu::Widgets::ColorEdit(const char* label, float* color, ImGuiColorEditFlags flags)
{
	if (!color)
		return false;
	label = label ? label : "";
	const float alpha = Sakura::Menu::Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
	ImFont* font = RowFont();
	const float font_size = FontSizeOf(font);
	const float row_h = 34.0f;
	const float swatch_w = 46.0f;
	const float swatch_h = 21.0f;
	const float avail_w = ImMax(120.0f, ImGui::GetContentRegionAvail().x);
	const ImVec2 pos = ImGui::GetCursorScreenPos();
	const float swatch_x = pos.x + avail_w - swatch_w;
	const float swatch_y = pos.y + (row_h - swatch_h) * 0.5f;
	ImGui::PushID(label);
	ImGui::PushID(color);
	ImGui::SetCursorScreenPos(pos);
	const bool row_pressed = ImGui::InvisibleButton("##lua_color_row", ImVec2(avail_w, row_h));
	const ImVec2 mouse = ImGui::GetIO().MousePos;
	const bool swatch_hovered = mouse.x >= swatch_x && mouse.x <= swatch_x + swatch_w && mouse.y >= swatch_y && mouse.y <= swatch_y + swatch_h;
	if (row_pressed && swatch_hovered)
		ImGui::OpenPopup("##lua_color_popup");

	const ImVec2 name_sz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
	DrawClippedText(dl, font, ImVec2(pos.x, pos.y + (row_h - name_sz.y) * 0.5f), avail_w - swatch_w - 12.0f, Sakura::Menu::Ui::TextColor(alpha), label);
	dl->AddRectFilled(ImVec2(swatch_x, swatch_y), ImVec2(swatch_x + swatch_w, swatch_y + swatch_h), ImGui::GetColorU32(ImVec4(color[0], color[1], color[2], color[3] * alpha)), 5.0f);
	dl->AddRect(ImVec2(swatch_x, swatch_y), ImVec2(swatch_x + swatch_w, swatch_y + swatch_h), swatch_hovered ? Sakura::Menu::Ui::AccentColor(alpha) : Sakura::Menu::Ui::BorderColor(alpha), 5.0f, 0, swatch_hovered ? 1.6f : 1.0f);

	bool changed = false;
	if (ImGui::IsPopupOpen("##lua_color_popup"))
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
		ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 10.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 4));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
		ImVec4 pbase = ThemedColor(cvar.visual_menu_color_widgets, alpha);
		ImVec4 phover = ImLerp(pbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
		ImVec4 pactive = ImLerp(pbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.10f);
		phover.w = alpha;
		pactive.w = alpha;
		ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_color_widgets, 0.99f * alpha)));
		ImGui::PushStyleColor(ImGuiCol_Border, Sakura::Menu::Ui::BorderColor(alpha));
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetColorU32(pbase));
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::GetColorU32(phover));
		ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::GetColorU32(pactive));
		ImGui::PushStyleColor(ImGuiCol_Text, Sakura::Menu::Ui::TextColor(alpha));
		if (ImGui::BeginPopup("##lua_color_popup"))
		{
			const ImGuiColorEditFlags picker_flags = ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar;
			if (ImGui::ColorPicker4("##picker", color, picker_flags | flags))
				changed = true;
			ImGui::EndPopup();
		}
		ImGui::PopStyleColor(6);
		ImGui::PopStyleVar(4);
	}
	ImGui::PopID();
	ImGui::PopID();
	return changed;
}

bool Sakura::Menu::Widgets::LuaButton(const char* label, bool full_width)
{
	label = label ? label : "";
	const float alpha = Sakura::Menu::Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
	ImFont* font = RowFont();
	const float font_size = FontSizeOf(font);
	const ImVec2 text_sz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
	const float height = 30.0f;
	const float avail_w = ImMax(48.0f, ImGui::GetContentRegionAvail().x);
	const float width = full_width ? avail_w : ImMin(avail_w, text_sz.x + 28.0f);
	const ImVec2 pos = ImGui::GetCursorScreenPos();
	ImGui::PushID(label);
	ImGui::SetCursorScreenPos(pos);
	const bool clicked = ImGui::InvisibleButton("##lua_button", ImVec2(width, height));
	const bool hovered = ImGui::IsItemHovered();
	ImGui::PopID();
	ImVec4 bg(cvar.visual_menu_color_widgets[0], cvar.visual_menu_color_widgets[1], cvar.visual_menu_color_widgets[2], alpha);
	if (hovered)
		bg = ImLerp(bg, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
	const ImVec2 bmax(pos.x + width, pos.y + height);
	dl->AddRectFilled(pos, bmax, ImGui::GetColorU32(bg), 8.0f);
	dl->AddRect(pos, bmax, Sakura::Menu::Ui::BorderColor(alpha), 8.0f, 0, 1.0f);
	DrawClippedText(dl, font, ImVec2(pos.x + (width - text_sz.x) * 0.5f, pos.y + (height - text_sz.y) * 0.5f), width - 10.0f, Sakura::Menu::Ui::TextColor(alpha), label);
	return clicked;
}

bool Sakura::Menu::Widgets::LuaCheckbox(const char* label, bool value)
{
	label = label ? label : "";
	const float alpha = Sakura::Menu::Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
	ImFont* font = RowFont();
	const float font_size = FontSizeOf(font);
	const float text_w = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label).x;
	const float toggle_w = 30.0f;
	const float toggle_h = 16.0f;
	const float gap = 10.0f;
	const float height = 28.0f;
	const float avail_w = ImMax(40.0f, ImGui::GetContentRegionAvail().x);
	const float width = ImMin(avail_w, toggle_w + gap + text_w);
	const ImVec2 pos = ImGui::GetCursorScreenPos();
	ImGui::PushID(label);
	ImGui::SetCursorScreenPos(pos);
	const bool pressed = ImGui::InvisibleButton("##lua_checkbox", ImVec2(width, height));
	const bool hovered = ImGui::IsItemHovered();
	const ImGuiID id = ImGui::GetItemID();
	ImGui::PopID();
	bool next = value;
	if (pressed)
		next = !next;

	static std::map<ImGuiID, float> toggle_anims;
	auto it = toggle_anims.find(id);
	if (it == toggle_anims.end())
		it = toggle_anims.emplace(id, next ? 1.0f : 0.0f).first;
	it->second = AnimApproach(it->second, next ? 1.0f : 0.0f, 20.0f);
	const float tv = it->second;

	if (hovered)
		dl->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.035f * alpha)), 4.0f);

	const ImVec2 sp(pos.x, pos.y + (height - toggle_h) * 0.5f);
	ImVec4 col_off = ThemedColor(cvar.visual_menu_slider_bg_color, alpha);
	ImVec4 col_on = (ImVec4)Sakura::Menu::GetMenuColor(alpha);
	col_on.w = alpha;
	ImVec4 col_track = ImLerp(col_off, col_on, tv);
	if (hovered)
		col_track = ImLerp(col_track, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
	dl->AddRectFilled(sp, ImVec2(sp.x + toggle_w, sp.y + toggle_h), ImGui::GetColorU32(col_track), 8.0f);
	const float knob_x = ImLerp(sp.x + 8.0f, sp.x + toggle_w - 8.0f, tv);
	if (tv > 0.01f)
		dl->AddCircleFilled(ImVec2(knob_x, sp.y + toggle_h * 0.5f), 10.5f, Sakura::Menu::Ui::AccentColor(0.14f * tv * alpha), 20);
	dl->AddCircleFilled(ImVec2(knob_x, sp.y + toggle_h * 0.5f), 6.0f, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, alpha)), 16);

	const ImVec2 name_sz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
	DrawClippedText(dl, font, ImVec2(pos.x + toggle_w + gap, pos.y + (height - name_sz.y) * 0.5f), width - toggle_w - gap, Sakura::Menu::Ui::TextColor(alpha), label);
	return next;
}

int Sakura::Menu::Widgets::LuaSliderInt(const char* label, int value, int min_value, int max_value)
{
	label = label ? label : "";
	if (max_value <= min_value)
		return value;
	const float alpha = Sakura::Menu::Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
	ImFont* font = RowFont();
	ImFont* small_font = SmallFont();
	const float font_size = FontSizeOf(font);
	const float small_size = FontSizeOf(small_font);
	const float height = 34.0f;
	const ImVec2 pos = ImGui::GetCursorScreenPos();
	const float avail_w = ImMax(120.0f, ImGui::GetContentRegionAvail().x);
	float track_w = 110.0f;
	if (avail_w < 260.0f)
		track_w = ImMax(54.0f, avail_w * 0.38f);
	const float track_x = pos.x + avail_w - track_w;
	const float center_y = pos.y + height * 0.5f;

	ImGui::PushID(label);
	ImGui::SetCursorScreenPos(pos);
	ImGui::InvisibleButton("##lua_slider", ImVec2(avail_w, height));
	const bool item_hovered = ImGui::IsItemHovered();
	const bool item_active = ImGui::IsItemActive();
	const ImGuiID id = ImGui::GetItemID();
	static ImGuiID drag_id = 0;
	const ImVec2 mouse = ImGui::GetIO().MousePos;
	const bool in_track = mouse.x >= track_x && mouse.x <= track_x + track_w && mouse.y >= pos.y && mouse.y <= pos.y + height;
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && item_hovered && in_track)
		drag_id = id;
	if (!item_active && drag_id == id)
		drag_id = 0;
	if (item_active && drag_id == id)
	{
		const float t = ImClamp((mouse.x - track_x) / track_w, 0.0f, 1.0f);
		const int next_value = min_value + static_cast<int>(floorf(t * static_cast<float>(max_value - min_value) + 0.5f));
		value = ImClamp(next_value, min_value, max_value);
	}
	ImGui::PopID();

	char value_buf[32];
	snprintf(value_buf, sizeof(value_buf), "%d", value);
	const ImVec2 value_sz = small_font->CalcTextSizeA(small_size, FLT_MAX, 0.0f, value_buf);
	const float value_right = track_x - 10.0f;
	const ImVec2 label_sz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
	const float label_max = ImMax(20.0f, value_right - value_sz.x - pos.x - 8.0f);
	DrawClippedText(dl, font, ImVec2(pos.x, pos.y + (height - label_sz.y) * 0.5f), label_max, Sakura::Menu::Ui::TextColor(alpha), label);
	dl->AddText(small_font, small_size, ImVec2(value_right - value_sz.x, center_y - value_sz.y * 0.5f), (item_hovered || item_active) ? Sakura::Menu::Ui::TextColor(alpha) : Sakura::Menu::Ui::MutedColor(alpha), value_buf);

	const float frac = (static_cast<float>(value) - static_cast<float>(min_value)) / static_cast<float>(max_value - min_value);
	dl->AddRectFilled(ImVec2(track_x, center_y - 2.0f), ImVec2(track_x + track_w, center_y + 2.0f), ImGui::GetColorU32(ThemedColor(cvar.visual_menu_slider_bg_color, alpha)), 2.0f);
	const float grab_x = track_x + frac * track_w;
	if (grab_x > track_x + 0.5f)
		dl->AddRectFilled(ImVec2(track_x, center_y - 2.0f), ImVec2(grab_x, center_y + 2.0f), Sakura::Menu::Ui::AccentColor(alpha), 2.0f);
	if (item_hovered || item_active)
		dl->AddCircleFilled(ImVec2(grab_x, center_y), 10.0f, Sakura::Menu::Ui::AccentColor(0.16f * alpha), 20);
	dl->AddCircleFilled(ImVec2(grab_x, center_y), (item_hovered || item_active) ? 7.0f : 6.0f, Sakura::Menu::Ui::AccentColor(alpha), 20);
	return value;
}

int Sakura::Menu::Widgets::LuaCombo(const char* label, int value, const char* items_separated_by_zeros)
{
	label = label ? label : "";
	std::vector<std::string> options;
	if (items_separated_by_zeros)
	{
		const char* p = items_separated_by_zeros;
		while (*p)
		{
			std::string option(p);
			options.push_back(option);
			p += option.size() + 1;
		}
	}
	if (options.empty())
		return value;
	if (value < 0 || value >= (int)options.size())
		value = 0;

	const float alpha = Sakura::Menu::Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
	ImFont* font = RowFont();
	ImFont* small_font = SmallFont();
	const float font_size = FontSizeOf(font);
	const float small_size = FontSizeOf(small_font);
	const float height = 32.0f;
	const ImVec2 pos = ImGui::GetCursorScreenPos();
	const float avail_w = ImMax(120.0f, ImGui::GetContentRegionAvail().x);
	ImGui::PushID(label);
	ImGui::SetCursorScreenPos(pos);
	const bool pressed = ImGui::InvisibleButton("##lua_combo_row", ImVec2(avail_w, height));
	const bool hovered = ImGui::IsItemHovered();
	if (pressed)
		ImGui::OpenPopup("##lua_combo_popup");
	if (hovered)
		dl->AddRectFilled(pos, ImVec2(pos.x + avail_w, pos.y + height), ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.03f * alpha)), 4.0f);

	const std::string& current = options[value];
	const ImVec2 value_sz = small_font->CalcTextSizeA(small_size, FLT_MAX, 0.0f, current.c_str());
	const float value_w = ImMin(value_sz.x, ImMin(avail_w * 0.5f, 160.0f));
	const float value_right = pos.x + avail_w - 14.0f;
	const ImVec2 label_sz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
	const float label_max = ImMax(20.0f, value_right - value_w - pos.x - 8.0f);
	DrawClippedText(dl, font, ImVec2(pos.x, pos.y + (height - label_sz.y) * 0.5f), label_max, Sakura::Menu::Ui::TextColor(alpha), label);
	const float value_y = pos.y + (height - value_sz.y) * 0.5f;
	if (value_sz.x <= value_w)
		dl->AddText(small_font, small_size, ImVec2(value_right - value_sz.x, value_y), Sakura::Menu::Ui::MutedColor(alpha), current.c_str());
	else
		DrawClippedText(dl, small_font, ImVec2(value_right - value_w, value_y), value_w, Sakura::Menu::Ui::MutedColor(alpha), current.c_str());
	const float arrow_x = pos.x + avail_w - 5.0f;
	const float arrow_y = pos.y + height * 0.5f;
	dl->AddTriangleFilled(ImVec2(arrow_x - 4.0f, arrow_y - 2.0f), ImVec2(arrow_x + 4.0f, arrow_y - 2.0f), ImVec2(arrow_x, arrow_y + 3.0f), Sakura::Menu::Ui::MutedColor(alpha));

	if (ImGui::IsPopupOpen("##lua_combo_popup"))
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
		ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
		ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_combo_bg_color, 0.99f * alpha)));
		ImGui::PushStyleColor(ImGuiCol_Border, Sakura::Menu::Ui::BorderColor(alpha));
		ImGui::PushStyleColor(ImGuiCol_Text, Sakura::Menu::Ui::TextColor(alpha));
		if (ImGui::BeginPopup("##lua_combo_popup"))
		{
			ImVec2 popup_pos = ImGui::GetWindowPos();
			(void)popup_pos;
			float list_h = ImMin(static_cast<float>(options.size()) * 28.0f, 240.0f);
			if (list_h < 28.0f)
				list_h = 28.0f;
			const float popup_w = ImClamp(avail_w, 150.0f, 340.0f);
			if (ImGui::BeginChild("##lua_combo_options", ImVec2(popup_w, list_h), false))
			{
				const float option_w = ImGui::GetContentRegionAvail().x;
				for (int i = 0; i < (int)options.size(); ++i)
				{
					ImGui::PushID(i);
					ImGui::SetCursorPos(ImVec2(0.0f, i * 28.0f));
					const bool clicked = ImGui::InvisibleButton("##lua_combo_option", ImVec2(option_w, 28.0f));
					const bool option_hovered = ImGui::IsItemHovered();
					const ImVec2 mn = ImGui::GetItemRectMin();
					const ImVec2 mx = ImGui::GetItemRectMax();
					ImDrawList* odl = ImGui::GetWindowDrawList();
					if (i == value)
						odl->AddRectFilled(mn, mx, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_color_subtab_selected, 0.95f * alpha)), 6.0f);
					else if (option_hovered)
						odl->AddRectFilled(mn, mx, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.05f * alpha)), 6.0f);
					const ImVec2 osz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, options[i].c_str());
					DrawClippedText(odl, font, ImVec2(mn.x + 8.0f, mn.y + (28.0f - osz.y) * 0.5f), ImMax(20.0f, option_w - 28.0f), Sakura::Menu::Ui::TextColor(alpha), options[i].c_str());
					if (i == value)
					{
						const float cxk = mx.x - 14.0f;
						const float cyk = mn.y + 14.0f;
						const ImU32 check_col = Sakura::Menu::Ui::AccentColor(alpha);
						odl->AddLine(ImVec2(cxk - 4.0f, cyk), ImVec2(cxk - 1.0f, cyk + 3.0f), check_col, 1.6f);
						odl->AddLine(ImVec2(cxk - 1.0f, cyk + 3.0f), ImVec2(cxk + 5.0f, cyk - 3.5f), check_col, 1.6f);
					}
					if (clicked)
					{
						value = i;
						ImGui::CloseCurrentPopup();
					}
					ImGui::PopID();
				}
			}
			ImGui::EndChild();
			ImGui::EndPopup();
		}
		ImGui::PopStyleColor(3);
		ImGui::PopStyleVar(3);
	}
	ImGui::PopID();
	return value;
}

float Sakura::Menu::Widgets::LuaKeyBind(const char* label, int key_value)
{
	label = label ? label : "";
	float key = static_cast<float>(key_value);
	if (key == -2.0f)
	{
		for (int i = 0; i < 255; ++i)
		{
			if (!keysmenu[i])
				continue;
			if (i == K_ESCAPE || i == static_cast<int>(cvar.gui_key))
			{
				key = -1.0f;
				break;
			}
			if (i == K_MOUSE1)
				continue;
			key = static_cast<float>(i);
			break;
		}
	}

	const float alpha = Sakura::Menu::Ui::CurrentAlpha();
	ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
	ImFont* font = RowFont();
	const float font_size = FontSizeOf(font);
	const float row_h = 32.0f;
	const float avail_w = ImMax(140.0f, ImGui::GetContentRegionAvail().x);
	const ImVec2 pos = ImGui::GetCursorScreenPos();
	ImGui::PushID(label);
	ImGui::SetCursorScreenPos(pos);
	const bool pressed = ImGui::InvisibleButton("##lua_keybind_row", ImVec2(avail_w, row_h));
	const bool hovered = ImGui::IsItemHovered();
	const bool right_clicked = ImGui::IsItemClicked(ImGuiMouseButton_Right);
	ImGui::PopID();
	if (right_clicked)
		key = -1.0f;
	else if (pressed)
		key = (key == -1.0f) ? -2.0f : -1.0f;
	if (hovered)
		dl->AddRectFilled(pos, ImVec2(pos.x + avail_w, pos.y + row_h), ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.03f * alpha)), 4.0f);

	const std::string key_text = (key == -1.0f) ? "None" : (key == -2.0f ? "..." : (KeyEventChar(static_cast<int>(key)) ? KeyEventChar(static_cast<int>(key)) : "Key"));
	const ImVec2 key_sz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, key_text.c_str());
	const float pill_w = ImMax(36.0f, key_sz.x + 16.0f);
	const ImVec2 pill_pos(pos.x + avail_w - pill_w, pos.y + (row_h - 20.0f) * 0.5f);
	const ImVec2 pill_max(pill_pos.x + pill_w, pill_pos.y + 20.0f);
	const ImVec2 label_sz = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label);
	DrawClippedText(dl, font, ImVec2(pos.x, pos.y + (row_h - label_sz.y) * 0.5f), ImMax(20.0f, avail_w - pill_w - 14.0f), Sakura::Menu::Ui::TextColor(alpha), label);
	const bool listening = key == -2.0f;
	const bool unbound = key == -1.0f;
	const ImU32 bg = listening ? Sakura::Menu::Ui::AccentColor(0.22f * alpha) : ImGui::GetColorU32(ThemedColor(cvar.visual_menu_slider_bg_color, unbound ? 0.55f * alpha : 0.85f * alpha));
	const ImU32 border = listening ? Sakura::Menu::Ui::AccentColor(alpha) : Sakura::Menu::Ui::BorderColor(unbound ? 0.65f * alpha : alpha);
	const ImU32 text_col = listening ? Sakura::Menu::Ui::AccentColor(alpha) : (unbound ? Sakura::Menu::Ui::MutedColor(alpha) : Sakura::Menu::Ui::TextColor(alpha));
	dl->AddRectFilled(pill_pos, pill_max, bg, 10.0f);
	dl->AddRect(pill_pos, pill_max, border, 10.0f, 0, 1.0f);
	DrawClippedText(dl, font, ImVec2(pill_pos.x + (pill_w - key_sz.x) * 0.5f, pill_pos.y + (20.0f - key_sz.y) * 0.5f), pill_w - 8.0f, text_col, key_text.c_str());
	return key;
}


// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------

void Sakura::Menu::Ui::DrawHeading(const char* title, const ImVec2& pos)
{
	if (!title || !title[0])
		return;
	ImFont* font = SmallFont();
	float fs = FontSizeOf(font);
	ImDrawList* dl = ImGui::GetWindowDrawList();
	dl->AddText(font, fs, ImVec2(pos.x, pos.y + 6.0f + (16.0f - fs) * 0.5f), AccentColor(), title);
}

namespace
{
	struct KeySlotLook
	{
		std::string text;
		bool listening = false;
		bool unbound = false;
	};

	KeySlotLook MakeKeySlotLook(const Sakura::Menu::KeySlot& slot)
	{
		KeySlotLook look;
		if (!slot.key)
		{
			look.text = "Key";
			return look;
		}
		const float key = *slot.key;
		if (key == -2.0f)
		{
			look.text = "...";
			look.listening = true;
			return look;
		}
		if (key == -1.0f)
		{
			look.text = slot.menu_key ? "Press a key" : "None";
			look.unbound = true;
			return look;
		}
		const char* name = KeyEventChar(static_cast<int>(key));
		look.text = (name && name[0]) ? name : "Key";
		return look;
	}

	float MeasureKeyPillWidth(const Sakura::Menu::KeySlot& slot)
	{
		const KeySlotLook look = MakeKeySlotLook(slot);
		const float text_w = MeasureSmall(look.text.c_str()).x;
		float width = text_w + 14.0f;
		if (width < 28.0f)
			width = 28.0f;
		if (width > 76.0f)
			width = 76.0f;
		return width;
	}

	bool HasInlineKeys(const Sakura::Menu::Ui::Item& item)
	{
		return item.type != Sakura::Menu::Ui::ItemType::Color && !item.keys.empty();
	}

	float InlineKeysWidth(const Sakura::Menu::Ui::Item& item)
	{
		float width = 0.0f;
		for (size_t i = 0; i < item.keys.size(); ++i)
		{
			width += MeasureKeyPillWidth(item.keys[i]);
			if (i + 1 < item.keys.size())
				width += kInlineKeyGap;
		}
		return width;
	}

	std::map<float*, float>& KeyCaptureRestoreMap()
	{
		static std::map<float*, float> m;
		return m;
	}

	void RestoreAllKeyCaptures()
	{
		auto& pending = KeyCaptureRestoreMap();
		for (auto& entry : pending)
		{
			if (entry.first)
				*entry.first = entry.second;
		}
		pending.clear();
	}

	void BeginInlineKeyCapture(float* key)
	{
		RestoreAllKeyCaptures();
		KeyCaptureRestoreMap()[key] = *key;
		*key = -2.0f;
	}

	void CompleteInlineKeyCapture(float* key, float value)
	{
		KeyCaptureRestoreMap().erase(key);
		*key = value;
	}

	void CancelInlineKeyCapture(float* key)
	{
		auto& pending = KeyCaptureRestoreMap();
		auto it = pending.find(key);
		if (it != pending.end())
		{
			*key = it->second;
			pending.erase(it);
		}
		else if (*key == -2.0f)
		{
			*key = -1.0f;
		}
	}

	void ProcessInlineKeyCapture(const Sakura::Menu::KeySlot& slot)
	{
		if (!slot.key || *slot.key != -2.0f)
			return;

		for (int i = 0; i < 255; ++i)
		{
			if (!keysmenu[i])
				continue;
			if (i == K_ESCAPE || (i == static_cast<int>(cvar.gui_key) && slot.key != &cvar.gui_key))
			{
				CancelInlineKeyCapture(slot.key);
				return;
			}
			if (i == K_MOUSE1)
				continue;
			CompleteInlineKeyCapture(slot.key, static_cast<float>(i));
			return;
		}
	}

	struct KnownKeybind
	{
		float* key = nullptr;
		const char* name = nullptr;
	};

	const KnownKeybind kKnownKeybinds[] =
	{
		{ &cvar.gui_key, "Menu Key" },
		{ &cvar.kz_bhop_key, "Bunnyhop" },
		{ &cvar.kz_fastrun_key, "Fast Run" },
		{ &cvar.kz_ground_strafe_key, "Ground Strafe" },
		{ &cvar.kz_jumpbug_key, "Jump Bug" },
		{ &cvar.kz_strafe_key, "Strafe" },
		{ &cvar.kz_strafe_toggle_key, "Strafe Toggle" },
		{ &cvar.route_rush_key, "Speedhack" },
		{ &cvar.misc_thirdperson_key, "Third person" },
		{ &cvar.legit_key, "Legit Fire" },
		{ &cvar.legit_trigger_key, "Triggerbot" },
		{ &cvar.rage_auto_fire_key, "Rage Fire" },
	};

	ImU32 KeyWarningColor(float alpha)
	{
		return ImGui::GetColorU32(ImVec4(1.0f, 0.76f, 0.25f, alpha));
	}

	void CollectKeyConflicts(float* key, std::vector<std::string>& out_conflicts)
	{
		out_conflicts.clear();
		if (!key || *key < 0.0f)
			return;

		const float value = *key;
		for (const KnownKeybind& known : kKnownKeybinds)
		{
			if (!known.key || known.key == key)
				continue;
			if (*known.key == value)
				out_conflicts.emplace_back(known.name);
		}
	}

	std::string JoinNames(const std::vector<std::string>& conflict_list)
	{
		std::string result;
		for (size_t i = 0; i < conflict_list.size(); ++i)
		{
			if (i > 0)
				result += ", ";
			result += conflict_list[i];
		}
		return result;
	}

	void DrawInlineKeys(const Sakura::Menu::Ui::Item& item, float start_x, float center_y, float alpha)
	{
		ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
		ImFont* font = SmallFont();
		const float font_size = FontSizeOf(font);
		float x = start_x;

		for (size_t i = 0; i < item.keys.size(); ++i)
		{
			const Sakura::Menu::KeySlot& slot = item.keys[i];
			ImGui::PushID(100 + static_cast<int>(i));
			ProcessInlineKeyCapture(slot);

			float width = MeasureKeyPillWidth(slot);
			const ImVec2 pill_pos(x, center_y - kInlineKeyHeight * 0.5f);
			ImGui::SetCursorScreenPos(pill_pos);
			const bool clicked = ImGui::InvisibleButton("##inline_key", ImVec2(width, kInlineKeyHeight));
			const bool hovered = ImGui::IsItemHovered();
			const bool right_clicked = ImGui::IsItemClicked(ImGuiMouseButton_Right);

			if (right_clicked)
				CompleteInlineKeyCapture(slot.key, -1.0f);
			else if (clicked && *slot.key != -2.0f)
				BeginInlineKeyCapture(slot.key);

			width = MeasureKeyPillWidth(slot);
			const ImVec2 pill_max(x + width, pill_pos.y + kInlineKeyHeight);
			const KeySlotLook look = MakeKeySlotLook(slot);
			const bool listening = look.listening;
			const bool unbound = look.unbound;
			std::vector<std::string> conflicts;
			CollectKeyConflicts(slot.key, conflicts);
			const bool has_conflict = !listening && !unbound && !conflicts.empty();
			const std::string conflict_names = has_conflict ? JoinNames(conflicts) : std::string();

			const ImU32 bg = listening
				? Sakura::Menu::Ui::AccentColor(0.22f * alpha)
				: (has_conflict
					? ImGui::GetColorU32(ImVec4(1.0f, 0.76f, 0.25f, 0.18f * alpha))
					: ImGui::GetColorU32(ThemedColor(cvar.visual_menu_slider_bg_color, (unbound ? 0.55f : 0.85f) * alpha)));
			const ImU32 border = listening
				? Sakura::Menu::Ui::AccentColor(alpha)
				: (has_conflict ? KeyWarningColor(alpha) : Sakura::Menu::Ui::BorderColor(unbound ? 0.65f * alpha : alpha));
			const ImU32 text_col = listening
				? Sakura::Menu::Ui::AccentColor(alpha)
				: (has_conflict ? KeyWarningColor(alpha) : (unbound ? Sakura::Menu::Ui::MutedColor(alpha) : Sakura::Menu::Ui::TextColor(alpha)));

			dl->AddRectFilled(pill_pos, pill_max, bg, kInlineKeyHeight * 0.5f);
			dl->AddRect(pill_pos, pill_max, border, kInlineKeyHeight * 0.5f, 0, 1.0f);
			if (has_conflict)
				dl->AddCircleFilled(ImVec2(pill_max.x - 4.0f, pill_pos.y + 4.0f), 2.0f, KeyWarningColor(alpha), 12);

			const ImVec2 text_size = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, look.text.c_str());
			const float text_y = center_y - text_size.y * 0.5f;
			if (text_size.x > width - 10.0f)
			{
				DrawClippedText(dl, font, ImVec2(pill_pos.x + 5.0f, text_y), width - 10.0f, text_col, look.text.c_str());
			}
			else
			{
				dl->AddText(font, font_size, ImVec2(pill_pos.x + (width - text_size.x) * 0.5f, text_y), text_col, look.text.c_str());
			}

			if (hovered)
			{
				const char* label = slot.label ? slot.label : "Key";
				if (listening)
					ImGui::SetTooltip("%s\nPress a key\nEsc: cancel", label);
				else if (unbound)
					ImGui::SetTooltip("%s\nLeft click: bind key", label);
				else if (has_conflict)
					ImGui::SetTooltip("%s: %s\nAlso bound to: %s\nLeft click: rebind\nRight click: clear", label, look.text.c_str(), conflict_names.c_str());
				else
					ImGui::SetTooltip("%s: %s\nLeft click: rebind\nRight click: clear", label, look.text.c_str());
			}

			ImGui::PopID();
			x += width + kInlineKeyGap;
		}
	}

	bool HasInlineColors(const Sakura::Menu::Ui::Item& item)
	{
		return item.type != Sakura::Menu::Ui::ItemType::Color && !item.colors.empty();
	}

	float InlineColorsWidth(const Sakura::Menu::Ui::Item& item)
	{
		const float count = static_cast<float>(item.colors.size());
		return count * kInlineSwatchSize + (count - 1.0f) * kInlineSwatchGap;
	}

	void DrawInlineColors(const Sakura::Menu::Ui::Item& item, float start_x, float center_y, float alpha)
	{
		ImDrawList* dl = ImGui::GetCurrentWindow()->DrawList;
		const float swatch_y = center_y - kInlineSwatchSize * 0.5f;
		const float time = static_cast<float>(ImGui::GetTime());
		float x = start_x;

		for (size_t i = 0; i < item.colors.size(); ++i)
		{
			const Sakura::Menu::ColorSlot& slot = item.colors[i];
			ImGui::PushID(static_cast<int>(i));
			const ImVec2 swatch_pos(x, swatch_y);
			const ImVec2 swatch_max(x + kInlineSwatchSize, swatch_y + kInlineSwatchSize);
			ImGui::SetCursorScreenPos(swatch_pos);
			const bool clicked = ImGui::InvisibleButton("##inline_color", ImVec2(kInlineSwatchSize, kInlineSwatchSize));
			const bool hovered = ImGui::IsItemHovered();
			bool rainbow_on = slot.rainbow && *slot.rainbow != 0.0f;

			if (slot.rainbow && ImGui::IsItemClicked(ImGuiMouseButton_Right))
			{
				rainbow_on = !rainbow_on;
				*slot.rainbow = rainbow_on ? 1.0f : 0.0f;
			}
			if (clicked)
				ImGui::OpenPopup("##inline_color_popup");

			ImVec4 swatch_col;
			if (rainbow_on)
			{
				float hue = fmodf(time * 0.22f + static_cast<float>(i) * 0.09f, 1.0f);
				if (hue < 0.0f)
					hue += 1.0f;
				float r = 0.0f, g = 0.0f, b = 0.0f;
				ImGui::ColorConvertHSVtoRGB(hue, 0.72f, 1.0f, r, g, b);
				swatch_col = ImVec4(r, g, b, alpha);
			}
			else
			{
				swatch_col = ImVec4(slot.color[0], slot.color[1], slot.color[2], slot.color[3] * alpha);
			}

			dl->AddRectFilled(swatch_pos, swatch_max, ImGui::GetColorU32(swatch_col), 4.0f);
			dl->AddRect(swatch_pos, swatch_max, hovered ? Sakura::Menu::Ui::AccentColor(alpha) : Sakura::Menu::Ui::BorderColor(alpha), 4.0f, 0, hovered ? 1.6f : 1.0f);

			if (hovered)
			{
				const char* label = slot.label ? slot.label : "Color";
				if (slot.rainbow)
					ImGui::SetTooltip("%s\nLeft click: color\nRight click: rainbow", label);
				else
					ImGui::SetTooltip("%s\nLeft click: color", label);
			}

			if (ImGui::IsPopupOpen("##inline_color_popup"))
			{
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
				ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 10.0f);
				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 4));
				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
				ImVec4 pbase = ThemedColor(cvar.visual_menu_color_widgets, alpha);
				ImVec4 phover = ImLerp(pbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
				ImVec4 pactive = ImLerp(pbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.10f);
				phover.w = alpha;
				pactive.w = alpha;
				ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_color_widgets, 0.99f * alpha)));
				ImGui::PushStyleColor(ImGuiCol_Border, Sakura::Menu::Ui::BorderColor(alpha));
				ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetColorU32(pbase));
				ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::GetColorU32(phover));
				ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::GetColorU32(pactive));
				ImGui::PushStyleColor(ImGuiCol_Text, Sakura::Menu::Ui::TextColor(alpha));
				if (ImGui::BeginPopup("##inline_color_popup"))
				{
					if (slot.label && slot.label[0])
					{
						ImGui::TextUnformatted(slot.label);
						ImGui::Separator();
					}
					const ImGuiColorEditFlags picker_flags = ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar;
					if (ImGui::ColorPicker4("##picker", slot.color, picker_flags))
					{
						if (slot.on_changed)
							slot.on_changed();
					}
					if (slot.rainbow)
					{
						bool on = *slot.rainbow != 0.0f;
						if (ImGui::Checkbox("Rainbow", &on))
							*slot.rainbow = on ? 1.0f : 0.0f;
					}
					ImGui::EndPopup();
				}
				ImGui::PopStyleColor(6);
				ImGui::PopStyleVar(4);
			}
			ImGui::PopID();
			x += kInlineSwatchSize + kInlineSwatchGap;
		}
	}
}

void Sakura::Menu::Ui::CancelKeyCapture()
{
	RestoreAllKeyCaptures();
}

void Sakura::Menu::Ui::DrawRow(const Item& item, int id, const ImVec2& pos, float width, RowOptions& opts)
{
	if (item.type == ItemType::Custom)
	{
		if (item.custom_draw)
			item.custom_draw(pos, width);
		return;
	}
	if (item.type == ItemType::Heading)
		return;

	ImGuiWindow* window = ImGui::GetCurrentWindow();
	if (window->SkipItems)
		return;

	ImGui::PushFont(RowFont());
	const float alpha = CurrentAlpha() * ImClamp(opts.alpha, 0.0f, 1.0f);
	ImDrawList* dl = window->DrawList;
	const float indent = opts.indent ? 42.0f : 0.0f;
	const float content_x = pos.x + indent;
	const float content_w = width - indent;
	const float center_y = pos.y + kRowContentH * 0.5f;
	const float bottom_y = pos.y + kRowContentH;

	// summary button geometry
	float summary_w = 0.0f;
	float summary_text_w = 0.0f;
	float summary_x = pos.x + width;
	if (opts.summary && opts.summary[0])
	{
		ImVec2 ssz = MeasureSmall(opts.summary);
		summary_text_w = ssz.x;
		summary_w = ssz.x + 4.0f + 7.0f;
		summary_x = pos.x + width - summary_w;
	}
	float main_w = content_w - (summary_w > 0.0f ? summary_w + 12.0f : 0.0f);
	if (main_w < 40.0f)
		main_w = ImMax(40.0f, content_w);

	const bool has_inline_keys = HasInlineKeys(item);
	const bool has_inline_colors = HasInlineColors(item);
	float inline_key_x = 0.0f;
	float inline_color_x = 0.0f;
	if (has_inline_keys || has_inline_colors)
	{
		const float keys_w = has_inline_keys ? InlineKeysWidth(item) : 0.0f;
		const float colors_w = has_inline_colors ? InlineColorsWidth(item) : 0.0f;
		const float section_gap = (keys_w > 0.0f && colors_w > 0.0f) ? kInlineSectionGap : 0.0f;
		const float inline_w = keys_w + section_gap + colors_w;
		const float inline_x = content_x + main_w - inline_w;
		inline_key_x = inline_x;
		inline_color_x = inline_x + keys_w + section_gap;
		main_w = ImMax(80.0f, main_w - inline_w - kInlineReserveGap);
	}

	ImGui::PushID(id);
	ImGuiID row_hover_id = window->GetID("##row_hover_anim");

	bool action_pressed = false;
	switch (item.type)
	{
	case ItemType::Toggle:
	{
		ImGui::SetCursorScreenPos(ImVec2(content_x, pos.y));
		bool pressed = ImGui::InvisibleButton("##row_toggle", ImVec2(main_w, kRowContentH));
		bool hovered = ImGui::IsItemHovered();
		if (pressed)
			*item.value = !(*item.value);
		float hover_anim = RowHoverAnim(row_hover_id, hovered);
		if (hover_anim > 0.001f)
			dl->AddRectFilled(ImVec2(content_x, pos.y), ImVec2(content_x + main_w, bottom_y), ImGui::GetColorU32(ImVec4(1, 1, 1, 0.03f * hover_anim * alpha)), 4.0f);

		const float sw = 30.0f, sh = 16.0f;
		ImVec2 sp(content_x, pos.y + (kRowContentH - sh) * 0.5f);
		bool on = *item.value != 0.0f;
		ToggleAnimState& ta = ToggleAnimMap()[item.value];
		ta.value = AnimApproach(ta.value, on ? 1.0f : 0.0f, 20.0f);
		ta.hover = AnimApproach(ta.hover, hovered ? 1.0f : 0.0f, 16.0f);
		float tv = ta.value;
		ImVec4 col_off = ThemedColor(cvar.visual_menu_slider_bg_color, alpha);
		ImVec4 col_on = (ImVec4)Sakura::Menu::GetMenuColor(alpha);
		col_on.w = alpha;
		ImVec4 col_track = ImLerp(col_off, col_on, tv);
		if (ta.hover > 0.001f)
			col_track = ImLerp(col_track, ImVec4(1, 1, 1, alpha), 0.06f * ta.hover);
		dl->AddRectFilled(sp, ImVec2(sp.x + sw, sp.y + sh), ImGui::GetColorU32(col_track), 8.0f);
		float knob_x = ImLerp(sp.x + 2.0f + 6.0f, sp.x + sw - 2.0f - 6.0f, tv);
		if (tv > 0.01f)
			dl->AddCircleFilled(ImVec2(knob_x, sp.y + sh * 0.5f), 10.5f, AccentColor(0.14f * tv * alpha), 20);
		dl->AddCircleFilled(ImVec2(knob_x, sp.y + sh * 0.5f), 6.0f, ImGui::GetColorU32(ImVec4(1, 1, 1, alpha)), 16);

		float label_x = content_x + sw + 12.0f;
		float label_avail = content_x + main_w - label_x;
		DrawLabelAndNote(dl, label_x, center_y, label_avail, item.label.c_str(), opts.note, opts.match);
		break;
	}
	case ItemType::Slider:
	{
		float track_w = 100.0f;
		if (main_w < 240.0f)
			track_w = ImMax(56.0f, main_w * 0.40f);
		const float track_x = content_x + main_w - track_w;

		ImGui::SetCursorScreenPos(ImVec2(track_x, pos.y));
		ImGui::InvisibleButton("##row_slider", ImVec2(track_w, kRowContentH));
		bool hovered = ImGui::IsItemHovered();
		bool active = ImGui::IsItemActive();
		ImGuiContext& g = *GImGui;
		bool changed = false;
		if ((active || (hovered && ImGui::IsMouseClicked(0))) && ImGui::IsMouseDown(0))
		{
			float t = ImClamp((g.IO.MousePos.x - track_x) / track_w, 0.0f, 1.0f);
			float value = item.min_value + t * (item.max_value - item.min_value);
			if (value != *item.value)
			{
				*item.value = value;
				changed = true;
			}
		}
		if (changed)
			ImGui::MarkItemEdited(ImGui::GetItemID());

		char value_buf[64] = {};
		if (!item.format.empty())
			ImGui::DataTypeFormatString(value_buf, IM_ARRAYSIZE(value_buf), ImGuiDataType_Float, item.value, item.format.c_str());
		else
			snprintf(value_buf, sizeof(value_buf), "%.0f", *item.value);

		ImFont* sf = SmallFont();
		const float sfs = FontSizeOf(sf);
		const ImVec2 value_sz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, value_buf);
		const float value_right = track_x - 12.0f;
		const float label_avail = ImMax(20.0f, value_right - value_sz.x - content_x - 8.0f);

		DrawLabelAndNote(dl, content_x, center_y, label_avail, item.label.c_str(), opts.note, opts.match);

		const ImU32 value_col = (hovered || active) ? TextColor(alpha) : MutedColor(alpha);
		dl->AddText(sf, sfs, ImVec2(value_right - value_sz.x, center_y - value_sz.y * 0.5f), value_col, value_buf);

		float frac = (item.max_value > item.min_value) ? ImClamp((*item.value - item.min_value) / (item.max_value - item.min_value), 0.0f, 1.0f) : 0.0f;
		ImVec2 track_min(track_x, center_y - 2.0f);
		ImVec2 track_max(track_x + track_w, center_y + 2.0f);
		dl->AddRectFilled(track_min, track_max, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_slider_bg_color, alpha)), 2.0f);
		float grab_x = track_min.x + frac * track_w;
		if (grab_x > track_min.x + 0.5f)
			dl->AddRectFilled(track_min, ImVec2(grab_x, track_max.y), AccentColor(alpha), 2.0f);
		float& shv = SliderAnimMap()[item.value];
		shv = AnimApproach(shv, (hovered || active) ? 1.0f : 0.0f, 18.0f);
		if (shv > 0.01f)
			dl->AddCircleFilled(ImVec2(grab_x, center_y), 10.0f, AccentColor(0.16f * shv * alpha), 20);
		dl->AddCircleFilled(ImVec2(grab_x, center_y), 6.0f + 1.0f * shv, AccentColor(alpha), 20);
		break;
	}
	case ItemType::Combo:
	{
		ImGui::SetCursorScreenPos(ImVec2(content_x, pos.y));
		bool pressed = ImGui::InvisibleButton("##row_combo", ImVec2(main_w, kRowContentH));
		bool hovered = ImGui::IsItemHovered();
		float hover_anim = RowHoverAnim(row_hover_id, hovered);
		if (hover_anim > 0.001f)
			dl->AddRectFilled(ImVec2(content_x, pos.y), ImVec2(content_x + main_w, bottom_y), ImGui::GetColorU32(ImVec4(1, 1, 1, 0.03f * hover_anim * alpha)), 4.0f);

		std::string value = ComboValueText(item);
		ImFont* sf = SmallFont();
		float sfs = FontSizeOf(sf);
		ImVec2 vsz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, value.c_str());
		float max_value_w = ImMin(main_w * 0.52f, 220.0f);
		float value_w = ImMin(vsz.x, ImMax(20.0f, max_value_w));
		float arrow_w = 12.0f;
		float value_right = content_x + main_w - arrow_w;
		float value_left = value_right - value_w;
		float label_avail = ImMax(24.0f, value_left - content_x - 8.0f);
		DrawLabelAndNote(dl, content_x, center_y, label_avail, item.label.c_str(), opts.note, opts.match);

		ImU32 muted = MutedColor(alpha);
		float vy = center_y - vsz.y * 0.5f;
		if (vsz.x <= value_w)
		{
			dl->AddText(sf, sfs, ImVec2(value_right - vsz.x, vy), muted, value.c_str());
		}
		else
		{
			// clip - note: current font is RowFont, so draw clipped small text manually
			DrawClippedText(dl, sf, ImVec2(value_left, vy), value_w, muted, value.c_str());
		}
		DrawArrow(dl, content_x + main_w - 5.0f, center_y, 4.0f, true, muted);

		static float combo_open_anim = 0.0f;
		if (pressed)
		{
			combo_open_anim = 0.0f;
			ImGui::OpenPopup("##combo_popup");
		}
		if (ImGui::IsPopupOpen("##combo_popup"))
		{
			combo_open_anim = AnimApproach(combo_open_anim, 1.0f, 22.0f);
			const float open_ease = EaseOutCubic(combo_open_anim);
			const float popup_alpha = alpha * (0.2f + 0.8f * combo_open_anim);
			float popup_w = ImClamp(main_w, 150.0f, 340.0f);
			ImGui::SetNextWindowPos(ImVec2(content_x, bottom_y + 2.0f + (1.0f - open_ease) * 6.0f), ImGuiCond_Always);
			ImGui::SetNextWindowSizeConstraints(ImVec2(popup_w, 0.0f), ImVec2(popup_w, 260.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
			ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
			ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_combo_bg_color, 0.99f * popup_alpha)));
			ImGui::PushStyleColor(ImGuiCol_Border, BorderColor(popup_alpha));
			ImGui::PushStyleColor(ImGuiCol_Text, TextColor(popup_alpha));
			if (ImGui::BeginPopup("##combo_popup"))
			{
				const int current = (int)(*item.value + 0.5f);
				float list_h = ImMin((float)item.options.size() * 28.0f, 240.0f);
				if (list_h < 28.0f)
					list_h = 28.0f;
				if (ImGui::BeginChild("##combo_options", ImVec2(0.0f, list_h), false))
				{
					float opt_w = ImGui::GetContentRegionAvail().x;
					for (int i = 0; i < (int)item.options.size(); ++i)
					{
						ImGui::PushID(i);
						bool clicked = ImGui::InvisibleButton("##opt", ImVec2(opt_w, 28.0f));
						bool opt_hovered = ImGui::IsItemHovered();
						ImVec2 mn = ImGui::GetItemRectMin();
						ImVec2 mx = ImGui::GetItemRectMax();
						ImDrawList* odl = ImGui::GetWindowDrawList();
						if (i == current)
							odl->AddRectFilled(mn, mx, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_color_subtab_selected, 0.95f * popup_alpha)), 6.0f);
						else if (opt_hovered)
							odl->AddRectFilled(mn, mx, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.05f * popup_alpha)), 6.0f);
						ImFont* ofont = RowFont();
						float ofs = FontSizeOf(ofont);
						ImVec2 osz = ofont->CalcTextSizeA(ofs, FLT_MAX, 0.0f, item.options[i].c_str());
						DrawClippedText(odl, ofont, ImVec2(mn.x + 8.0f, mn.y + (28.0f - osz.y) * 0.5f), ImMax(20.0f, opt_w - 32.0f), TextColor(popup_alpha), item.options[i].c_str());
						if (i == current)
						{
							const float cxk = mx.x - 14.0f;
							const float cyk = mn.y + 14.0f;
							const ImU32 check_col = AccentColor(popup_alpha);
							odl->AddLine(ImVec2(cxk - 4.0f, cyk), ImVec2(cxk - 1.0f, cyk + 3.0f), check_col, 1.6f);
							odl->AddLine(ImVec2(cxk - 1.0f, cyk + 3.0f), ImVec2(cxk + 5.0f, cyk - 3.5f), check_col, 1.6f);
						}
						if (clicked)
						{
							*item.value = (float)i;
							ImGui::CloseCurrentPopup();
						}
						ImGui::PopID();
					}
				}
				ImGui::EndChild();
				ImGui::EndPopup();
			}
			ImGui::PopStyleColor(3);
			ImGui::PopStyleVar(3);
		}
		break;
	}
	case ItemType::Button:
	{
		ImGui::SetCursorScreenPos(ImVec2(content_x, pos.y));
		bool pressed = ImGui::InvisibleButton("##row_button", ImVec2(main_w, kRowContentH));
		bool hovered = ImGui::IsItemHovered();
		float hover_anim = RowHoverAnim(row_hover_id, hovered);
		ImGuiID press_id = window->GetID("##row_button_press");
		float& press_anim = ButtonPressMap()[press_id];
		if (pressed)
			press_anim = 1.0f;
		press_anim = AnimApproach(press_anim, 0.0f, 9.0f);
		if (hover_anim > 0.001f)
			dl->AddRectFilled(ImVec2(content_x, pos.y), ImVec2(content_x + main_w, bottom_y), ImGui::GetColorU32(ImVec4(1, 1, 1, 0.035f * hover_anim * alpha)), 4.0f);
		if (press_anim > 0.001f)
			dl->AddRectFilled(ImVec2(content_x, pos.y), ImVec2(content_x + main_w, bottom_y), AccentColor(0.18f * press_anim * alpha), 4.0f);
		const float chev_w = 10.0f;
		DrawLabelAndNote(dl, content_x, center_y, ImMax(20.0f, main_w - chev_w - 6.0f), item.label.c_str(), opts.note, opts.match);
		const float chev_x = content_x + main_w - 4.0f + 2.0f * hover_anim;
		DrawChevron(dl, chev_x, center_y, 4.0f, hovered ? AccentColor(alpha) : MutedColor(alpha), 1.5f);
		if (pressed)
			action_pressed = true;
		break;
	}
	case ItemType::Keybind:
	{
		float& key = *item.key;
		static float restore_key = -1.0f;
		if (item.menu_key)
		{
			if (key != -1.0f)
				restore_key = key;
			if (key == -1.0f)
			{
				for (int i = 0; i < 255; ++i)
				{
					if (keysmenu[i])
					{
						if (i == K_MOUSE1 || i == K_ESCAPE)
							break;
						key = (float)i;
					}
				}
			}
		}
		else if (key == -2.0f)
		{
			for (int i = 0; i < 255; ++i)
			{
				if (keysmenu[i])
				{
					if (i == K_ESCAPE || i == cvar.gui_key)
					{
						key = -1.0f;
						break;
					}
					key = (float)i;
				}
			}
		}

		ImU32 vcol = MutedColor(alpha);
		std::string value = KeybindValueText(item, &vcol);
		ImFont* sf = SmallFont();
		float sfs = FontSizeOf(sf);
		ImVec2 vsz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, value.c_str());
		float max_value_w = ImMin(130.0f, main_w * 0.45f);
		float value_w = ImMin(vsz.x, max_value_w);
		float value_right = content_x + main_w;
		float value_left = value_right - value_w;
		float label_avail = ImMax(24.0f, value_left - content_x - 10.0f);

		ImGui::SetCursorScreenPos(ImVec2(content_x, pos.y));
		bool pressed = ImGui::InvisibleButton("##row_key", ImVec2(main_w, kRowContentH));
		bool hovered = ImGui::IsItemHovered();
		if (pressed)
		{
			if (item.menu_key)
				key = (key == -1.0f) ? restore_key : -1.0f;
			else
				key = (key == -1.0f) ? -2.0f : -1.0f;
			vcol = MutedColor(alpha);
			value = KeybindValueText(item, &vcol);
			vsz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, value.c_str());
			value_w = ImMin(vsz.x, max_value_w);
			value_left = value_right - value_w;
			label_avail = ImMax(24.0f, value_left - content_x - 10.0f);
		}
		std::vector<std::string> conflicts;
		CollectKeyConflicts(item.key, conflicts);
		const std::string conflict_names = JoinNames(conflicts);
		if (!conflicts.empty())
			vcol = KeyWarningColor(alpha);
		float hover_anim = RowHoverAnim(row_hover_id, hovered);
		if (hover_anim > 0.001f)
			dl->AddRectFilled(ImVec2(content_x, pos.y), ImVec2(content_x + main_w, bottom_y), ImGui::GetColorU32(ImVec4(1, 1, 1, 0.03f * hover_anim * alpha)), 4.0f);
		DrawLabelAndNote(dl, content_x, center_y, label_avail, item.label.c_str(), opts.note, opts.match);
		float vy = center_y - vsz.y * 0.5f;
		if (vsz.x <= value_w)
			dl->AddText(sf, sfs, ImVec2(value_right - vsz.x, vy), vcol, value.c_str());
		else
			DrawClippedText(dl, sf, ImVec2(value_left, vy), value_w, vcol, value.c_str());
		if (hovered && !conflicts.empty())
			ImGui::SetTooltip("Also bound to: %s", conflict_names.c_str());
		break;
	}
	case ItemType::Input:
	{
		float input_w = ImMin(200.0f, ImMax(100.0f, main_w * 0.55f));
		float label_avail = main_w - input_w - 12.0f;
		DrawLabelAndNote(dl, content_x, center_y, label_avail, item.label.c_str(), opts.note, opts.match);

		float input_x = content_x + main_w - input_w;
		float input_h = 26.0f;
		ImGui::SetCursorScreenPos(ImVec2(input_x, pos.y + (kRowContentH - input_h) * 0.5f));
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 5));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
		ImVec4 wbase = ThemedColor(cvar.visual_menu_color_widgets, alpha);
		ImVec4 whole = ImLerp(wbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
		ImVec4 wactive = ImLerp(wbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.10f);
		whole.w = alpha;
		wactive.w = alpha;
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetColorU32(wbase));
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::GetColorU32(whole));
		ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::GetColorU32(wactive));
		ImGui::PushStyleColor(ImGuiCol_Border, BorderColor(alpha));
		ImGui::PushStyleColor(ImGuiCol_Text, TextColor(alpha));
		ImGui::PushStyleColor(ImGuiCol_TextDisabled, MutedColor(alpha));
		ImGui::PushItemWidth(input_w);
		ImGui::InputTextWithHint("##input_field", item.hint.empty() ? nullptr : item.hint.c_str(), item.input_buf, item.input_size);
		ImGui::PopItemWidth();
		ImGui::PopStyleColor(6);
		ImGui::PopStyleVar(3);
		break;
	}
	case ItemType::Color:
	{
		const float swatch_w = 50.0f, swatch_h = 21.0f;
		const float mini_w = 26.0f, mini_h = 14.0f;
		float controls_w = swatch_w + (item.rainbow ? (mini_w + 8.0f) : 0.0f);
		float label_avail = main_w - controls_w - 12.0f;
		DrawLabelAndNote(dl, content_x, center_y, label_avail, item.label.c_str(), opts.note, opts.match);

		float swatch_x = content_x + main_w - swatch_w;
		float swatch_y = pos.y + (kRowContentH - swatch_h) * 0.5f;

		if (item.rainbow)
		{
			float mini_x = swatch_x - 8.0f - mini_w;
			float mini_y = pos.y + (kRowContentH - mini_h) * 0.5f;
			ImGui::SetCursorScreenPos(ImVec2(mini_x, mini_y));
			bool toggled = ImGui::InvisibleButton("##rainbow", ImVec2(mini_w, mini_h));
			bool hovered = ImGui::IsItemHovered();
			if (toggled)
				*item.rainbow = !(*item.rainbow);
			bool on = *item.rainbow != 0.0f;
			ImU32 track = on
				? AccentColor(alpha)
				: ImGui::GetColorU32(ThemedColor(cvar.visual_menu_slider_bg_color, alpha));
			dl->AddRectFilled(ImVec2(mini_x, mini_y), ImVec2(mini_x + mini_w, mini_y + mini_h), track, mini_h * 0.5f);
			float kx = on ? mini_x + mini_w - 2.0f - 5.0f : mini_x + 2.0f + 5.0f;
			dl->AddCircleFilled(ImVec2(kx, mini_y + mini_h * 0.5f), 5.0f, ImGui::GetColorU32(ImVec4(1, 1, 1, alpha)), 12);
			if (hovered)
				ImGui::SetTooltip("Rainbow");
		}

		ImGui::SetCursorScreenPos(ImVec2(swatch_x, swatch_y));
		ImVec4 col(item.value[0], item.value[1], item.value[2], item.value[3]);
		ImGui::PushStyleColor(ImGuiCol_Border, BorderColor(alpha));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
		if (ImGui::ColorButton("##swatch", col, ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_AlphaPreview, ImVec2(swatch_w, swatch_h)))
			ImGui::OpenPopup("##color_popup");
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();

		if (ImGui::IsPopupOpen("##color_popup"))
		{
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
			ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 10.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 4));
			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
			ImVec4 pbase = ThemedColor(cvar.visual_menu_color_widgets, alpha);
			ImVec4 phover = ImLerp(pbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.06f);
			ImVec4 pactive = ImLerp(pbase, ImVec4(1.0f, 1.0f, 1.0f, alpha), 0.10f);
			phover.w = alpha;
			pactive.w = alpha;
			ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::GetColorU32(ThemedColor(cvar.visual_menu_color_widgets, 0.99f * alpha)));
			ImGui::PushStyleColor(ImGuiCol_Border, BorderColor(alpha));
			ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetColorU32(pbase));
			ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::GetColorU32(phover));
			ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::GetColorU32(pactive));
			ImGui::PushStyleColor(ImGuiCol_Text, TextColor(alpha));
			if (ImGui::BeginPopup("##color_popup"))
			{
				const ImGuiColorEditFlags picker_flags = ImGuiColorEditFlags_NoDragDrop | ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar;
				if (ImGui::ColorPicker4("##picker", item.value, picker_flags))
				{
					if (item.on_changed)
						item.on_changed();
				}
				ImGui::EndPopup();
			}
			ImGui::PopStyleColor(6);
			ImGui::PopStyleVar(4);
		}
		break;
	}
	default:
		break;
	}

	if (has_inline_keys)
		DrawInlineKeys(item, inline_key_x, center_y, alpha);
	if (has_inline_colors)
		DrawInlineColors(item, inline_color_x, center_y, alpha);

	if (summary_w > 0.0f)
	{
		ImGuiID sum_anim_id = window->GetID("##row_summary_anim");
		ImGui::SetCursorScreenPos(ImVec2(summary_x, pos.y));
		bool sp = ImGui::InvisibleButton("##row_summary", ImVec2(summary_w, kRowContentH));
		bool sh = ImGui::IsItemHovered();
		ImU32 scol = sh ? TextColor(alpha) : MutedColor(alpha);
		ImFont* sf = SmallFont();
		float sfs = FontSizeOf(sf);
		ImVec2 ssz = sf->CalcTextSizeA(sfs, FLT_MAX, 0.0f, opts.summary);
		float ty = center_y - ssz.y * 0.5f;
		dl->AddText(sf, sfs, ImVec2(summary_x, ty), scol, opts.summary);
		float& anim = SummaryAnimMap()[sum_anim_id];
		anim = AnimApproach(anim, opts.summary_open ? 1.0f : 0.0f, 16.0f);
		DrawRotatedArrow(dl, summary_x + summary_text_w + 4.0f + 3.5f, center_y, 3.5f, 3.14159265f * anim, scol);
		if (sp)
			opts.summary_clicked = true;
	}

	dl->AddLine(ImVec2(pos.x, bottom_y + 0.5f), ImVec2(pos.x + width, bottom_y + 0.5f), RowLineColor(alpha), 1.0f);

	ImGui::PopID();
	ImGui::PopFont();

	if (action_pressed && item.action)
		item.action();
}
