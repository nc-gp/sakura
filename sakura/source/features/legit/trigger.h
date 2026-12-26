#ifndef _TRIGGER_
#define _TRIGGER_

namespace Sakura
{
	namespace Triggerbot
	{
		extern int	iTargetTrigger;
		extern bool TriggerKeyStatus;

		void CaptureOriginalCmd(const usercmd_s* cmd);
		void Trigger(usercmd_s* cmd);
		void DrawTarget(playeraim_t& Aim);
		void Draw();
	};
}

#endif
