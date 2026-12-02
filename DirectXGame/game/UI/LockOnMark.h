#pragma once
#include "KamataEngine.h"

// 前方宣言
class LockOnTarget;

class LockOnMark {
public:

	// 初期化
    void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, LockOnTarget* target);
   
	// 更新
    void Update();
    
	// 描画
    void Draw();

    LockOnTarget* GetTarget() const {
        return target_;
    }

private:
	// モデル
    KamataEngine::Model* model_ = nullptr;

	// カメラ
    KamataEngine::Camera* camera_ = nullptr;

	// ワールド変換データ
    KamataEngine::WorldTransform worldTransform_;
    
    // マークのオフセット位置
	float offset_ = 5.0f;

    //
    LockOnTarget* target_ = nullptr;
};