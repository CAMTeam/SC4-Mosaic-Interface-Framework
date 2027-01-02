// How often something of the game is read: seldom while nothing happens, often for a moment after the player did something.
#pragma once
#include <algorithm>
#include <cstdint>

class Pace
{
public:
	static constexpr uint64_t kLively = 33;            // milliseconds between two readings after something happened
	static constexpr uint64_t kLivelyFor = 400;        // milliseconds. Most windows of the game have changed by then

	explicit constexpr Pace(uint64_t calm) : calm_(calm) {}

	bool IsDue(uint64_t now) const { return now >= next_; }
	// Call after every reading, which began at `now`. One that took long must not come so often that the game stutters.
	void Done(uint64_t now, uint64_t took = 0)
	{
		last_ = now;
		distance_ = std::max(kLively, took * kRest);
		next_ = now + (now < livelyUntil_ ? std::min(distance_, calm_) : calm_);
	}
	// Something happened. The game answers only after this frame. While the mouse pulls something this comes in every frame, so
	// the readings still keep their distance.
	void Wake(uint64_t now)
	{
		livelyUntil_ = now + kLivelyFor;
		next_ = std::min(next_, std::max(now + 1, last_ + distance_));
	}

private:
	static constexpr uint64_t kRest = 5;               // at most a fifth of the time for readings

	uint64_t calm_;
	uint64_t distance_ = kLively;
	uint64_t next_ = 0, last_ = 0, livelyUntil_ = 0;
};
