#pragma once

#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

namespace Sakura
{
	namespace Menu
	{
		struct ColorSlot
		{
			const char* label = nullptr;
			float* color = nullptr;
			float* rainbow = nullptr;
			std::function<void()> on_changed;
		};

		struct KeySlot
		{
			const char* label = nullptr;
			float* key = nullptr;
			bool menu_key = false;
		};

		namespace Widgets
		{
			bool Checkbox(const char* label, float* v, std::initializer_list<ColorSlot> colors = {}, std::initializer_list<KeySlot> keys = {});
			bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format, std::initializer_list<ColorSlot> colors = {});
			bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* format);
			bool Combo(const char* label, float* current_item, const char* items_separated_by_zeros, int popup_max_height_in_items = -1);
			bool Combo(const char* label, float* current_item, const char* items_separated_by_zeros, std::initializer_list<ColorSlot> colors);

			// Immediate-mode menu-styled controls used by Lua scripts (luabind.cpp).
			bool ColorEdit(const char* label, float* color, ImGuiColorEditFlags flags = 0);
			bool LuaButton(const char* label, bool full_width = false);
			bool LuaCheckbox(const char* label, bool value);
			int LuaSliderInt(const char* label, int value, int min_value, int max_value);
			int LuaCombo(const char* label, int value, const char* items_separated_by_zeros);
			float LuaKeyBind(const char* label, int key);
		}

		namespace Ui
		{
			enum class ItemType
			{
				Toggle,
				Slider,
				Combo,
				Button,
				Keybind,
				Color,
				Input,
				Custom,
				Heading
			};

			struct Item
			{
				ItemType type = ItemType::Button;
				std::string label;
				float* value = nullptr;
				float min_value = 0.0f;
				float max_value = 1.0f;
				std::string format;
				std::vector<std::string> options;
				std::function<void()> action;
				float* key = nullptr;
				bool menu_key = false;
				float* rainbow = nullptr;
				std::function<void()> on_changed;
				char* input_buf = nullptr;
				size_t input_size = 0;
				std::string hint;
				std::function<void(const ImVec2& pos, float width)> custom_draw;
				float height = 39.0f;
				std::vector<ColorSlot> colors;
				std::vector<KeySlot> keys;
			};

			struct RowOptions
			{
				bool indent = false;
				const char* note = nullptr;
				const char* summary = nullptr;
				const char* match = nullptr;
				bool summary_open = false;
				bool summary_clicked = false;
				float alpha = 1.0f;
			};

			void BeginPage();
			const std::vector<Item>& Items();

			void Checkbox(const char* label, float* v, std::initializer_list<ColorSlot> colors = {}, std::initializer_list<KeySlot> keys = {});
			void SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format, std::initializer_list<ColorSlot> colors = {});
			void Combo(const char* label, float* current_item, const char* items_separated_by_zeros, std::initializer_list<ColorSlot> colors = {});
			void Button(const char* label, std::function<void()> onClick);
			void Keybind(const char* label, float* key, bool menu_key = false);
			void Color(const char* label, float* color, float* rainbow = nullptr, std::function<void()> onChanged = {});
			void Input(const char* label, char* buf, size_t size, const char* hint = nullptr);
			void Custom(std::function<void(const ImVec2& pos, float width)> draw, float height = 39.0f);
			void Heading(const char* title);
			void CancelKeyCapture();

			float CurrentAlpha();
			ImU32 AccentColor(float alpha = 1.0f);
			ImU32 TextColor(float alpha = 1.0f);
			ImU32 MutedColor(float alpha = 1.0f);
			ImU32 RowLineColor(float alpha = 1.0f);
			ImU32 BorderColor(float alpha = 1.0f);

			float RowHeight();
			float HeadingHeight();
			void DrawHeading(const char* title, const ImVec2& pos);
			void DrawRow(const Item& item, int id, const ImVec2& pos, float width, RowOptions& opts);
		}
	}
}
