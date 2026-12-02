#pragma once
#include "KamataEngine.h"
#include "input/Input.h"
#include <list>
#include "LockOnTarget/LockOnTarget.h"

class Player;

class Boss : public LockOnTarget {
public:
	// 初期化
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera);

	// 更新
	void Update();

	// 描画
	void Draw();

	//void Attack();

	// 当たり判定の時の敵の位置を取得
	KamataEngine::Vector3 GetPosition();

	// 衝突時処理
	void OnCollosion(int damage);

	// ボスの半径
	const float& GetRadius() const { return kRadius; }

	// デスフラグ取得
	bool IsDead() const override {
		return isDead_;
	}

	// ワールド座標を取得
	KamataEngine::Vector3 GetWorldPosition() const override;

	// ロックオン済みか取得
	bool IsLockedOn() const override {
		return isLockedOn_;
	}

	// ロックオン状態を設定
	void SetLockedOn(bool isLockedOn) override {
		isLockedOn_ = isLockedOn;
	}

	int GetHP() { return bossHp_; }

	int GetMaxHP() { return maxBossHp_; }

	// プレイヤーのセッター
	void SetPlayer(Player* player) { player_ = player; }

	// 座標のせッター
	void SetPosition(const KamataEngine::Vector3& position) {
		worldTranseform_.translation_ = position;
	}

	// デストラクタ
	~Boss();

private:
	// ワールド変換データ
	KamataEngine::WorldTransform worldTranseform_;
	// モデル
	KamataEngine::Model* model_ = nullptr;

	KamataEngine::Camera* camera_ = nullptr;

	// ボスの出現処理
	bool isPop_ = false;

	// 半径
	const float kRadius = 10.0f;

	// ボスの体力
	int32_t bossHp_ = 302;
	int32_t maxBossHp_ = 302;

	// デフラグ
	bool isDead_ = false;

	float speed_ = 0.0125f;

	float rotateAngle_ = 0.0f;

	// キーボード入力
	KamataEngine::Input* input_ = nullptr;

	// 弾の生成クールタイム
	float bulletCoolTime_ = 1.0f;

	// プレイヤー
	Player* player_ = nullptr;

	// ロックオン状態
	bool isLockedOn_ = false;
};