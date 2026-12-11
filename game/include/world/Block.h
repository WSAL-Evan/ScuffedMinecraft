#pragma once

#include <wv/pch.h>

namespace ScuffedMinecraft
{
	struct Block
	{
		std::string name;
		bool solid = true;
		bool transparent = false;
		int lightBlocked = 0;
		bool emitsLight = false;
		int lightLevel = 15;
	};
}