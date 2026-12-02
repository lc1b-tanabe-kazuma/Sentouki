#define NOMINMAX
#include "Player.h"
#include "MyMath.h"
#include "enemy/Enemy.h"
#include "PlayerState/NormalState.h"
#include "PlayerState/InvincibleState.h"

using namespace KamataEngine;

void Player::Initialize(Model* model, Camera* camera, Model* bulletModel, Aim* aim) {
	model_ = model;
	camera_ = camera;
	bulletModel_ = bulletModel;

	// ワールドトランスフォームの初期化
	worldTransform_.Initialize();
	worldTransform_.translation_ = { 0.0f, 0.0f, 0.0f };
	worldTransform_.scale_ = { 1.3f, 1.3f, 1.3f };
	worldTransform_.rotation_.y = 3.14f / 2.0f;

	input_ = Input::GetInstance();

	aim_ = aim;

	// 通常状態で開始
	currentState_ = std::make_unique<NormalState>();
}

void Player::OnCollision() {

	// 無敵状態、または無敵状態への切り替え待ちなら何もしない
	if(IsInvincible()) {
		return;
	}

	if(currentState_) {
		currentState_->OnCollision(this);
	}
}

// 敵が削除されたときに呼び出される
void Player::ClearBulletTarget(LockOnTarget* target) {
	for(PlayerBullet* bullet : bullets_) {
		bullet->ClearTarget(target);
	}
}

Player::~Player() {
	// 弾の解放
	for(PlayerBullet* bullet : bullets_) {
		delete bullet;
	}
	bullets_.clear();
}

void Player::Update() {

	// 保留中のState切り替えを反映
	if(pendingState_) {
		currentState_ = std::move(pendingState_);
	}

	Move();

	// 弾の更新
	for(PlayerBullet* bullet : bullets_) {
		bullet->Update();
	}

	// デスフラグが立った弾を削除
	bullets_.remove_if([](PlayerBullet* bullet) {
		if(bullet->IsDead()) {
			delete bullet;
			return true;
		}
		return false;
		});

	// 現在のStateを更新
	if(currentState_) {
		currentState_->Update(this);
	}

	// Stateの更新中に要求された切り替えを反映
	if(pendingState_) {
		currentState_ = std::move(pendingState_);
	}
}

void Player::Draw() {

	// 弾の描画
	for(PlayerBullet* bullet : bullets_) {
		bullet->Draw(*camera_);
	}

	// Stateによってプレイヤーの表示を制御
	if(currentState_ && !currentState_->IsVisible()) {
		return;
	}

	// プレイヤーの描画
	model_->Draw(worldTransform_, *camera_);
}

// 移動処理
void Player::Move() {
	if(input_->PushKey(DIK_W)) {
		worldTransform_.translation_.y += moveSpeed_;
	}

	if(input_->PushKey(DIK_S)) {
		worldTransform_.translation_.y -= moveSpeed_;
	}

	if(input_->PushKey(DIK_A)) {
		worldTransform_.translation_.x -= moveSpeed_;
	}

	if(input_->PushKey(DIK_D)) {
		worldTransform_.translation_.x += moveSpeed_;
	}

	// 制限を設ける
	worldTransform_.translation_.x = std::max(worldTransform_.translation_.x, -kMoveLimitX);
	worldTransform_.translation_.x = std::min(worldTransform_.translation_.x, +kMoveLimitX);
	worldTransform_.translation_.y = std::max(worldTransform_.translation_.y, -kMoveLimitY);
	worldTransform_.translation_.y = std::min(worldTransform_.translation_.y, kMoveLimitY);

	// 前進速度
	const float speed = 0.1f;

	// Z軸方向に前進
	worldTransform_.translation_.z += speed;

	// ワールド変換行列の更新
	WorldTransformUpdate(worldTransform_);
}

void Player::Attack(LockOnTarget* target) {

	// 弾を生成
	PlayerBullet* newBullet = new PlayerBullet();

	Vector3 bulletDir;

	if(target != nullptr) {

		// ロックオンしている場合
		Vector3 targetPos = target->GetWorldPosition();

		// プレイヤー → 敵
		bulletDir =
			Normalize(targetPos - GetWorldPosition());

	} else {

		// ロックオンしていない場合は今まで通り
		Vector3 targetPos = aim_->GetPositionOnPlane(kAimZ);

		// プレイヤー → 交点
		bulletDir =
			Normalize(targetPos - GetWorldPosition());
	}

	Vector3 bulletVelocity =
		bulletDir * kBulletSpeed;

	// 弾の初期化
	newBullet->Initialize(
		bulletModel_,
		GetWorldPosition(),
		bulletVelocity,
		target
	);

	// リストへ追加
	bullets_.push_back(newBullet);
}

Vector3 Player::GetWorldPosition() const { return worldTransform_.translation_; }