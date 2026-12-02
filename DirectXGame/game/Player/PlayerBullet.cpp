#include "PlayerBullet.h"
#include "MYMath.h"
#include "imgui.h"
#include "LockOnTarget/LockOnTarget.h"

using namespace KamataEngine;

void PlayerBullet::Initialize(Model* model, const Vector3& position, Vector3& velocity, LockOnTarget* target) {

	// NULLポインタのチェック
	assert(model);

	// 引数として受け取ったデータをメンバ変数に記録する
	model_ = model;

	// この弾が狙っている敵を記録
	target_ = target;

	// ワールド変換の初期化
	worldTranseform_.Initialize();

	worldTranseform_.translation_ = position;

	velocity_ = velocity;

	// 向き
	worldTranseform_.rotation_.y = 3.14f / 2.0f;

	WorldTransformUpdate(worldTranseform_);
}

void PlayerBullet::Update() {

	// すでに消滅している弾は更新しない
	if(isDead_) {
		return;
	}

	// 時間経過で弾を消す
	if(--deathTimer_ <= 0) {
		isDead_ = true;
		return;
	}

	// ロックオンしている場合
	if(target_ != nullptr) {

		// ターゲットが死亡していたら弾を消す
		if(target_->IsDead()) {
			isDead_ = true;
			return;
		}

		// ターゲットの位置を取得
		Vector3 bulletPos = worldTranseform_.translation_;
		Vector3 targetPos = target_->GetWorldPosition();

		Vector3 direction = targetPos - bulletPos;
		direction = Normalize(direction);

		velocity_ = direction * kBulletSpeed;
	}

	// 移動
	worldTranseform_.translation_ += velocity_;

	WorldTransformUpdate(worldTranseform_);
}

void PlayerBullet::Draw(const Camera& camera) {

	// 描画
	model_->Draw(worldTranseform_, camera);
}

Vector3 PlayerBullet::GetPosition() {
	// ワールド座標を入れる変数
	Vector3 worldPos;
	// ワールド行列の平行移動成分を取得（ワールド座標）
	worldPos.x = worldTranseform_.matWorld_.m[3][0];
	worldPos.y = worldTranseform_.matWorld_.m[3][1];
	worldPos.z = worldTranseform_.matWorld_.m[3][2];
	return worldPos;
}