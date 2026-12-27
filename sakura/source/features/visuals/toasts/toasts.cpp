#include "../../../client.h"
#include <cstdarg>

std::vector<ToastInfo> toasts;

namespace
{
	constexpr size_t kMaxToasts = 8;
	constexpr float kToastHeight = 32.0f;
	constexpr float kToastSpacing = 6.0f;
	constexpr float kToastMinWidth = 120.0f;
	constexpr float kToastRounding = 8.0f;
	constexpr float kAccentWidth = 3.0f;
	constexpr float kLeftPadding = 19.0f;
	constexpr float kRightPadding = 14.0f;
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

	ImDrawList* toastDraw = ImGui::GetCurrentWindow()->DrawList;
	ImFont* font = ImGui::GetFont();
	if (!font)
		font = ImGui::GetDefaultFont();
	const float fontSize = ImGui::GetFontSize();

	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	const float center_x = displaySize.x * 0.5f;
	float cursor_y = cvar.notifications_y;

	const float text_r = cvar.notifications_text_color[0];
	const float text_g = cvar.notifications_text_color[1];
	const float text_b = cvar.notifications_text_color[2];
	const float bg_r = cvar.notifications_bg_color[0];
	const float bg_g = cvar.notifications_bg_color[1];
	const float bg_b = cvar.notifications_bg_color[2];
	const float time_r = cvar.notifications_bg_time_color[0];
	const float time_g = cvar.notifications_bg_time_color[1];
	const float time_b = cvar.notifications_bg_time_color[2];
	const bool textOnly = cvar.notifications_text_only != 0.0f;

	for (unsigned i = toasts.size(); i-- > 0;)
	{
		ToastInfo* currentToast = &toasts[i];

		if (currentToast->get_phase() == ToastPhase_Expired)
		{
			Toast::Remove(static_cast<int>(i));
			continue;
		}

		const std::string& text = currentToast->get_title();
		float opacity = currentToast->get_fade_percent();
		if (opacity < 0.0f)
			opacity = 0.0f;
		else if (opacity > 1.0f)
			opacity = 1.0f;

		const ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.c_str());
		const float card_width = textOnly
			? textSize.x
			: ImMax(textSize.x + kLeftPadding + kRightPadding, kToastMinWidth);

		float toast_x = cvar.notifications_x;
		if (toast_x < center_x - card_width * 0.5f)
		{
			// left-anchored
		}
		else if (toast_x > center_x + card_width * 0.5f)
		{
			toast_x -= card_width;
		}
		else
		{
			toast_x = center_x - card_width * 0.5f;
		}

		const int duration = currentToast->get_duration();
		const uint64_t elapsed = currentToast->get_elapsed_time();
		const float fadeMs = cvar.notifications_fade > 1.0f ? cvar.notifications_fade : 1.0f;
		float fadeIn = static_cast<float>(elapsed) / fadeMs;
		if (fadeIn < 0.0f)
			fadeIn = 0.0f;
		else if (fadeIn > 1.0f)
			fadeIn = 1.0f;
		const float eased = 1.0f - (1.0f - fadeIn) * (1.0f - fadeIn);
		const float slide_y = -(1.0f - eased) * 6.0f;

		const float toast_y = cursor_y + slide_y;

		if (!textOnly)
		{
			// soft drop shadow
			toastDraw->AddRectFilled(
				{ toast_x + 2.0f, toast_y + 3.0f },
				{ toast_x + card_width + 2.0f, toast_y + kToastHeight + 3.0f },
				ImColor(0.0f, 0.0f, 0.0f, opacity * 0.22f),
				kToastRounding);

			// card body and subtle border
			toastDraw->AddRectFilled(
				{ toast_x, toast_y },
				{ toast_x + card_width, toast_y + kToastHeight },
				ImColor(bg_r, bg_g, bg_b, opacity * 0.94f),
				kToastRounding);
			toastDraw->AddRect(
				{ toast_x, toast_y },
				{ toast_x + card_width, toast_y + kToastHeight },
				ImColor(text_r, text_g, text_b, opacity * 0.14f),
				kToastRounding,
				0,
				1.0f);

			// left accent bar
			toastDraw->AddRectFilled(
				{ toast_x + 8.0f, toast_y + 7.0f },
				{ toast_x + 8.0f + kAccentWidth, toast_y + kToastHeight - 8.0f },
				ImColor(text_r, text_g, text_b, opacity * 0.85f),
				kAccentWidth * 0.5f);

			// progress track and remaining-time fill
			const float track_x0 = toast_x + kLeftPadding + 1.0f;
			const float track_x1 = toast_x + card_width - kRightPadding;
			const float track_y0 = toast_y + kToastHeight - 5.0f;
			const float track_y1 = toast_y + kToastHeight - 3.0f;
			const float track_w = ImMax(track_x1 - track_x0, 0.0f);
			toastDraw->AddRectFilled(
				{ track_x0, track_y0 },
				{ track_x1, track_y1 },
				ImColor(text_r, text_g, text_b, opacity * 0.12f),
				1.0f);
			if (duration > 0 && track_w > 0.0f)
			{
				const uint64_t durationMs = static_cast<uint64_t>(duration);
				const uint64_t remainingMs = elapsed < durationMs ? durationMs - elapsed : 0;
				const float progress = durationMs > 0
					? static_cast<float>(remainingMs) / static_cast<float>(durationMs)
					: 0.0f;
				if (progress > 0.0f)
				{
					toastDraw->AddRectFilled(
						{ track_x0, track_y0 },
						{ track_x0 + track_w * progress, track_y1 },
						ImColor(time_r, time_g, time_b, opacity),
						1.0f);
				}
			}
		}

		const float text_x = textOnly ? toast_x : toast_x + kLeftPadding;
		const float text_y = toast_y + (kToastHeight - textSize.y) * 0.5f - (textOnly ? 0.0f : 1.0f);
		toastDraw->AddText(font, fontSize, { text_x, text_y }, ImColor(text_r, text_g, text_b, opacity), text.c_str());

		cursor_y += kToastHeight + kToastSpacing;
	}
}
