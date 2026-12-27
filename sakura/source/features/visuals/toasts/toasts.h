#ifndef _TOAST_
#define _TOAST_

#include <cstdint>
#include <string>

typedef int ToastPhase;

enum ToastPhase_
{
	ToastPhase_FadeIn,
	ToastPhase_Wait,
	ToastPhase_FadeOut,
	ToastPhase_Expired,
	ToastPhase_COUNT
};

class ToastInfo
{
private:
	int durationMs;
	std::string title;
	uint64_t creationTime;
	bool stackable;

public:
	ToastInfo(int displaySeconds, const std::string& text, const bool allowStacking = false)
		: durationMs(displaySeconds > 0 ? displaySeconds * 1000 : 0),
		  title(text),
		  creationTime(GetTickCount64()),
		  stackable(allowStacking)
	{
	}

	const std::string& get_title() const { return this->title; }
	int get_duration() const { return this->durationMs; }
	uint64_t get_creation_time() const { return this->creationTime; }
	uint64_t get_elapsed_time() const { return GetTickCount64() - this->creationTime; }
	bool is_stackable() const { return this->stackable; }

	void refresh(const int displaySeconds)
	{
		this->durationMs = displaySeconds > 0 ? displaySeconds * 1000 : 0;
		this->creationTime = GetTickCount64();
	}

	ToastPhase get_phase() const
	{
		const uint64_t elapsed = get_elapsed_time();
		const uint64_t fade = cvar.notifications_fade > 1.0f
			? static_cast<uint64_t>(cvar.notifications_fade)
			: 1;
		const uint64_t waitEnd = static_cast<uint64_t>(this->durationMs) + fade;

		if (elapsed > waitEnd + fade)
			return ToastPhase_Expired;
		if (elapsed > waitEnd)
			return ToastPhase_FadeOut;
		if (elapsed > fade)
			return ToastPhase_Wait;
		return ToastPhase_FadeIn;
	}

	float get_fade_percent() const
	{
		const uint64_t elapsed = get_elapsed_time();
		const float fade = cvar.notifications_fade > 1.0f ? cvar.notifications_fade : 1.0f;
		const uint64_t fadeMs = static_cast<uint64_t>(fade);
		const uint64_t waitEnd = static_cast<uint64_t>(this->durationMs) + fadeMs;
		const ToastPhase phase = get_phase();

		if (phase == ToastPhase_FadeIn)
		{
			const float value = static_cast<float>(elapsed) / fade;
			return value > 1.0f ? 1.0f : value;
		}
		if (phase == ToastPhase_FadeOut)
		{
			const float value = 1.0f - static_cast<float>(elapsed - waitEnd) / fade;
			return value < 0.0f ? 0.0f : value;
		}

		return 1.0f;
	}
};

extern std::vector<ToastInfo> toasts;

namespace Toast
{
	void Create(int displaySeconds, const char* text, ...);
	void CreateStackable(int displaySeconds, const char* text, ...);
	void Remove(int toastIndex);
	void Clear();
	void Render();
}

#endif
