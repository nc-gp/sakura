#pragma once

namespace Sakura
{
	constexpr int InjectorWidth = 360;
	constexpr int InjectorHeight = 264;

	void Init();
	void InitStyles();
	void Inject();

	namespace Menu
	{
		void Draw();
	};
};
