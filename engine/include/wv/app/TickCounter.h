#pragma once

#include <wv/pch.h>

namespace WillowVox
{
	class TickCounter
	{
	public:
		TickCounter(double tickLength)
			: _tickLength(tickLength) {}

		int Advance(double deltaTime)
		{
			_tickTimer += deltaTime;
			int ticks = _tickTimer / _tickLength;
			_tickTimer -= ticks * _tickLength;
			ticks = std::min(ticks, 10);
			_totalTicks += ticks;
			return ticks;
		}

		uint32_t GetTotalTicks() const { return _totalTicks; }
		double GetTickTime() const { return _tickTimer; }
		double GetTickPercent() const { return _tickTimer / _tickLength; }

	private:
		double _tickLength;
		double _tickTimer = 0.0;
		uint32_t _totalTicks = 0;
	};
}