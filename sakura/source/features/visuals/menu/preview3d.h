#pragma once

#include <string>
#include <vector>

namespace Sakura
{
	namespace Preview3D
	{
		constexpr int kTextureWidth = 220;
		constexpr int kTextureHeight = 350;

		enum class PreviewTarget
		{
			Enemy = 0,
			Local = 1,
			World = 2,
		};

		struct PreviewLine
		{
			float x0 = 0.0f;
			float y0 = 0.0f;
			float x1 = 0.0f;
			float y1 = 0.0f;
		};

		struct PreviewOverlay
		{
			bool valid = false;
			float boxX = 0.0f;
			float boxY = 0.0f;
			float boxW = 0.0f;
			float boxH = 0.0f;
			float originX = 0.0f;
			float originY = 0.0f;
			std::string modelName;
			std::vector<PreviewLine> skeleton;
			std::vector<PreviewLine> hitboxes;
		};

		void Render(PreviewTarget target);
		void Shutdown();
		bool IsRendering();
		PreviewTarget GetTarget();
		void RenderStudioModel();
		void ApplyDrawState();
		bool HasTexture();
		unsigned int GetTextureId();
		void RotateCamera(float deltaX, float deltaY);
		void ResetCamera();
		const PreviewOverlay& GetOverlay();
	};
};
