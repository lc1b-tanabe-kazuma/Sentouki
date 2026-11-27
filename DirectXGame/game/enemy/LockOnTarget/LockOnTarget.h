#pragma once
#include "KamataEngine.h"

class LockOnTarget {
public:
	virtual ~LockOnTarget() = default;

	virtual KamataEngine::Vector3 GetWorldPosition() const = 0;
	virtual bool IsDead() const = 0;
};