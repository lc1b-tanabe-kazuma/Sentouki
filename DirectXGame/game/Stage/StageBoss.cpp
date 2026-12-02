#include "StageBoss.h"

StageBoss::StageBoss(Boss* boss) : boss_(boss) { }

bool StageBoss::IsClear() {
	if(boss_ == nullptr) {
		return false;
	}

	return boss_->IsDead();
}