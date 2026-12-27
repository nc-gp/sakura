#include "../../../client.h"
#include <cstdarg>

std::vector<ToastInfo> toasts;

namespace
{
	constexpr size_t kMaxToasts = 8;
}

void Toast::Create(int displaySeconds, const char* text, ...)
{
	if (!text)
		return;

	char buffer[512] = {};
	va_list args;
	va_start(args, text);
	_vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, text, args);
	va_end(args);

	const std::string message(buffer);

	// Refresh duplicate notifications instead of stacking identical alerts.
	for (ToastInfo& toast : toasts)
	{
		if (toast.get_title() == message)
		{
			toast.refresh(displaySeconds);
			return;
		}
	}

	while (toasts.size() >= kMaxToasts)
		toasts.erase(toasts.begin());

	toasts.emplace_back(displaySeconds, message);
}

void Toast::Remove(int toastIndex)
{
	if (toastIndex < 0 || static_cast<size_t>(toastIndex) >= toasts.size())
		return;

	toasts.erase(toasts.begin() + toastIndex);
}

void Toast::Clear()
{
	toasts.clear();
}

void Toast::Render()
{
	if (!cvar.notifications_enable || toasts.empty())
		return;

	ImVec2 Screen;
	Screen.x = cvar.notifications_x;
	Screen.y = cvar.notifications_y;

	ImDrawList* toastDraw = ImGui::GetCurrentWindow()->DrawList;

	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	const float center_x = displaySize.x * 0.5f;

	for (unsigned i = toasts.size(); i-- > 0;)
	{
		ToastInfo* currentToast = &toasts[i];

		if (currentToast->get_phase() == ToastPhase_Expired)
		{
			Toast::Remove(static_cast<int>(i));
			continue;
		}

		const std::string text = currentToast->get_title();
		float opacity = currentToast->get_fade_percent();
		if (opacity < 0.0f)
			opacity = 0.0f;
		else if (opacity > 1.0f)
			opacity = 1.0f;

		const int label_size = static_cast<int>(ImGui::CalcTextSize(text.c_str(), NULL, true).x);
		const int duration = currentToast->get_duration();
		const uint64_t elapsed = GetTickCount64() - currentToast->get_creation_time();
		int remaining_time = 0;
		if (duration > 0 && elapsed < static_cast<uint64_t>(duration))
			remaining_time = duration - static_cast<int>(elapsed);

		int bg_width = duration > 0
			? static_cast<int>((static_cast<int64_t>(remaining_time) * (label_size + 12)) / duration)
			: 0;
		if (bg_width > label_size + 12)
			bg_width = label_size + 12;
		if (bg_width < 0)
			bg_width = 0;

		float toast_x = cvar.notifications_x;
		if (toast_x < center_x - label_size / 2.0f)
			toast_x = cvar.notifications_x;
		else if (toast_x > center_x + label_size / 2.0f)
			toast_x = cvar.notifications_x - label_size - 12.0f;
		else
			toast_x = center_x - label_size / 2.0f;

		const float toast_y = Screen.y;
		if (!cvar.notifications_text_only)
		{
			toastDraw->AddRectFilled({ toast_x, toast_y }, { toast_x + label_size + 12.0f, toast_y + 16.0f }, ImColor(cvar.notifications_bg_color[0], cvar.notifications_bg_color[1], cvar.notifications_bg_color[2], opacity), 8.0f);
			toastDraw->AddRectFilled({ toast_x, toast_y }, { toast_x + static_cast<float>(bg_width), toast_y + 16.0f }, ImColor(cvar.notifications_bg_time_color[0], cvar.notifications_bg_time_color[1], cvar.notifications_bg_time_color[2], opacity * 0.35f), 8.0f);
			toastDraw->AddLine({ toast_x + 4.0f, toast_y + 16.0f }, { toast_x + label_size + 12.0f - 4.0f, toast_y + 16.0f }, Sakura::Menu::GetMenuColor(opacity), 1.5f);
		}

		toastDraw->AddText({ toast_x + 7.0f, toast_y + 1.0f }, ImColor(cvar.notifications_text_color[0], cvar.notifications_text_color[1], cvar.notifications_text_color[2], opacity), text.c_str());

		Screen.y += 20.0f;
	}
}
