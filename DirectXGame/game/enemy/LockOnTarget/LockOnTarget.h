#pragma once
#include "KamataEngine.h"

class LockOnTarget {
public:
	virtual ~LockOnTarget() = default;

	virtual KamataEngine::Vector3 GetWorldPosition() const = 0;
	virtual bool IsDead() const = 0;

	// ロックオン状態を取得
	virtual bool IsLockedOn() const = 0;

	// ロックオン状態を設定
	virtual void SetLockedOn(bool isLockedOn) = 0;
};