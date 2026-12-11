#pragma once

#include <wv/pch.h>

namespace WillowVox
{
	enum class CullMode : uint8_t { None, Back };
	enum class BlendMode : uint8_t { None, Alpha, Invert };

	struct MaterialSettings
	{
		bool depthTest = true;
		bool depthWrite = true;
		bool cutout = false;
		CullMode cull = CullMode::Back;
		BlendMode blend = BlendMode::None;

		// For use in pipeline lookup
		bool operator==(const MaterialSettings& other) const noexcept
		{
			// We deliberately leave out cutout because it doesn't change the pipeline
			return depthTest == other.depthTest && depthWrite == other.depthWrite &&
				cull == other.cull && blend == other.blend;
		}
	};
}