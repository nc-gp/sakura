#pragma once

namespace Sakura
{
	constexpr int InjectorWidth = 420;
	constexpr int InjectorHeight = 520;

	void Init();
	void InitStyles();
	void Inject();

	namespace Menu
	{
		void Draw();
	};
};
