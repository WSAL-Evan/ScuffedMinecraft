#pragma once

namespace WillowVox
{
	enum class RenderStage
	{
		Opaque,
		Cutout,
		Transparent
	};
	inline constexpr RenderStage renderStages[] = { RenderStage::Opaque, RenderStage::Cutout, RenderStage::Transparent };
	inline constexpr int renderStageCount = static_cast<int>(RenderStage::Transparent) + 1;
}