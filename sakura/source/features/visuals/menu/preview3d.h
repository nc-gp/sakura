#pragma once

namespace Sakura
{
	namespace Preview3D
	{
		constexpr int kTextureWidth = 220;
		constexpr int kTextureHeight = 350;

		void Render();
		void Shutdown();
		bool IsRendering();
		bool HasTexture();
		unsigned int GetTextureId();
	};
};
