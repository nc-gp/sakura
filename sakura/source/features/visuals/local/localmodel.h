#pragma once

struct entity_state_s;
struct model_s;

namespace Sakura
{
	namespace LocalModel
	{
		void Initialize();
		void ResetCache();
		void Refresh();
		void PrepareStudioDraw(entity_state_s* pplayer);
		void FinishStudioDraw();
		const char* ComboItems();
		int SelectionRevision();
		model_s* GetSelectedModel();
	}
}
