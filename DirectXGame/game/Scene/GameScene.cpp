#define NOMINMAX
#include "Scene/GameScene.h"
#include "engine/sceneEngine/SceneManager.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <numbers>
#include "MyMath.h"
#include "Stage/StageScore.h"
#include "Stage/StageBoss.h"

using namespace std;
using namespace KamataEngine;

GameScene::~GameScene() {
	delete player_;
	delete modelPlayer_;
	delete modelBullet_;
	delete aim_;
	for(Enemy* enemy : enemies_) {
		delete enemy;
	}
	delete modelEnemy_;
	delete modelSkydome_;
	delete skydome_;
	delete modelGround_;
	delete ground_;
	delete drawNumber_;
	delete boss_;
	delete modelBoss_;

	// ロックオンマークの解放
	for(LockOnMark* mark : lockOnMarks_) {
		delete mark;
	}

	// ロックオンマークモデルの解放
	delete modelLockOn_;

	// クリア条件の解放
	delete clearCondition_;

	// 敵のロックマンリストの解放
	lockOnTargets_.clear();

	// 敵の出現コマンドの解放
	enemyPopComands.str("");

	// BGM停止
	Audio::GetInstance()->StopWave(voiceHandle_);
}

void GameScene::Initialize() {

	// ステージ番号を設定
	StageNumber_ = SceneManager::GetInstance()->GetStage();

	// カメラの初期化
	camera_.Initialize();

	//
	worldTransform_.Initialize();

	// エイムの初期化
	aim_ = new Aim();
	aim_->Initialize(&camera_);

	// プレイヤーの初期化
	player_ = new Player();
	modelPlayer_ = Model::CreateFromOBJ("player", true);
	modelBullet_ = Model::CreateFromOBJ("playerBullet", true);
	player_->Initialize(modelPlayer_, &camera_, modelBullet_, aim_);

	// 敵モデル
	modelEnemy_ = Model::CreateFromOBJ("enemy", true);

	// 敵のロックマンマークモデル
	modelLockOn_ = Model::CreateFromOBJ("mark", true);

	// ボスが出現するステージ
	if(StageNumber_ == 1) {

		// ボスモデル
		modelBoss_ = Model::CreateFromOBJ("enemy", true);
		boss_ = new Boss();
		boss_->Initialize(modelBoss_, &camera_);

		OutputDebugStringA("Boss Initialize OK\n");
	}

	// 天球
	modelSkydome_ = Model::CreateFromOBJ("skydome", true);
	skydome_ = new Skydome;
	skydome_->Initialize(modelSkydome_, &camera_);

	// 地面モデルの作成
	modelGround_ = Model::CreateFromOBJ("Ground", true);

	// 地面の生成
	ground_ = new Ground();

	// 地面の初期化
	ground_->Initialize(modelGround_, &camera_);

	// SEの読み込み
	SEHandle_ = Audio::GetInstance()->LoadWave("audio/SE/Lockon.wav");
	Audio::GetInstance()->SetVolume(SEAudioHandle_, 1.0f);

	// 数字描画の初期化
	drawNumber_ = new DrawNumber();
	drawNumber_->Initialize(TextureManager::Load("UI/number.png"), Vector2(1000.0f, 32.0f));

	score_ = 0;

	// BGMの読み込みと再生
	soundDataHandle_ = Audio::GetInstance()->LoadWave("audio/BGM/game.wav");
	voiceHandle_ = Audio::GetInstance()->PlayWave(soundDataHandle_, true, 0.025f);

	// ヒット音のロード
	hitSoundHandle_ = Audio::GetInstance()->LoadWave("audio/SE/HitShot.wav");

	// プレイヤー被弾音のロード
	damageSoundHandle_ = Audio::GetInstance()->LoadWave("audio/SE/hidan.wav");

	// クリア条件の設定
	switch(StageNumber_) {
	case 0:
		clearCondition_ = new StageScore(&score_);
		break;

	case 1:
		clearCondition_ = new StageBoss(boss_);
		break;
	}
}

// ゲームシーンの更新
void GameScene::Update() {

	enemies_.remove_if([this](Enemy* enemy) {

		enemy->OutFlag();

		if(enemy->IsDead() || enemy->IsOut()) {

			// ロックオン対象から削除
			lockOnTargets_.remove(enemy);

			// この敵に対応するマークを削除
			lockOnMarks_.remove_if([enemy](LockOnMark* mark) {

				if(mark->GetTarget() == enemy) {
					delete mark;
					return true;
				}

				return false;
				});

			// プレイヤーの弾のターゲットをクリア
			player_->ClearBulletTarget(enemy);

			delete enemy;
			return true;
		}

		return false;
		});

	// 敵が全て消えたら最初から出現し直す
	if(enemies_.empty()) {
		// 既存のコマンドストリームをクリアしてファイルから再読み込みする
		LoadEnemyPopData(); // Resources/enemyPopData.csv を再読み込み

		// 待機状態を解除して即実行できるようにする
		waitTimer_ = 0;
	}

	// 照準の更新
	aim_->Update();

	// 現在照準が合っている敵を取得
	Ray ray = aim_->GetRayFromMouse();

	std::list<LockOnTarget*> targets =
		FindLockOnTargets(ray);

	// ロックオン対象に追加
	for(LockOnTarget* target : targets) {

		// すでに一度ロックオンされている敵は対象外
		if(target->IsLockedOn()) {
			continue;
		}

		// ロックオン済みにする
		target->SetLockedOn(true);

		// ロックオン対象に追加
		lockOnTargets_.push_back(target);

		// マークを作成
		LockOnMark* mark = new LockOnMark();

		// このマークが追いかける敵を指定
		mark->Initialize(modelLockOn_, &camera_, target);

		// マークをリストに追加
		lockOnMarks_.push_back(mark);

		// 音をならす
		Audio::GetInstance()->PlayWave(SEHandle_, false, 1.0f);
	}

	// 攻撃する時
	if(aim_->IsAttac()) {

		// ロックオンした対象すべてに弾を発射
		for(LockOnTarget* target : lockOnTargets_) {
			player_->Attack(target);
		}

		// 発射したらロックオン解除
		lockOnTargets_.clear();
	}

#ifdef DEBUG
	ImGui::Begin("camera");
	ImGui::DragFloat3("rote", &camera_.rotation_.x, 0.1f);
	ImGui::DragFloat3("transe", &camera_.translation_.x, 0.1f);
	ImGui::End();
	camera_.UpdateMatrix();
#endif // DEBUG

	// 敵のスクリプト実行
	UpdateEnemyPopcomand();

	// 敵キャラの更新
	for(Enemy* enemy : enemies_) {
		enemy->Update();
	}

	// プレイヤーの更新
	player_->Update();

	// カメラをプレイヤーに追従させる
	Vector3 playerPos = player_->GetWorldPosition();

	camera_.translation_ = {
		playerPos.x,
		playerPos.y + 5.0f,
		playerPos.z - 30.0f
	};

	camera_.UpdateMatrix();

	// ボスの更新
	if(boss_ != nullptr) {
		boss_->Update();

		boss_->SetPosition(
			Vector3(0.0f, -10.0f, playerPos.z + 50.0f)
		);
	}

	// 当たり判定
	OnCollision();

	// ロックオンマークの更新
	for(LockOnMark* mark : lockOnMarks_) {
		mark->Update();
	}

	// 数字描画の更新
	drawNumber_->Update(static_cast<int>(score_));

	ground_->Update();
	skydome_->Update();

	// クリア条件をチェック
	if(clearCondition_->IsClear()) {

		// 音を止める
		if(Audio::GetInstance()->IsPlaying(voiceHandle_)) {
			Audio::GetInstance()->StopWave(voiceHandle_);
		}

		// ゲームクリアシーンに遷移
		SceneManager::GetInstance()->ChangeScene("GameClear");
	}
}

// マウスのワールド座標を取得
Vector3 GameScene::GetMouseWorldPosition() {
	Ray ray = aim_->GetRayFromMouse();

	// z = 0 の平面との交点
	float t = -ray.origin.z / ray.direction.z;

	return { ray.origin.x + ray.direction.x * t, ray.origin.y + ray.direction.y * t, 0.0f };
}

// 敵のスクリプトファイル読み込み
void GameScene::LoadEnemyPopData() {

	// ファイルを開く
	ifstream file;

	// ステージ番号に応じて読み込むファイルを変更
	string filePath = "Resources/enemy/enemyPopData" + to_string(StageNumber_) + ".csv";
	file.open(filePath);

#ifdef DEBUG
	assert(file.is_open());
#endif // DEBUG

	// ファイルの内容を文字列ストリームにコピー
	enemyPopComands << file.rdbuf();

	// ファイルを閉じる
	file.close();
}

// 敵のスクリプト実行
void GameScene::UpdateEnemyPopcomand() {

	// 待機処理
	if(isWaiting_) {
		// 待機タイマーをデクリメント
		waitTimer_--;
		// タイマーが0になったら待機終了
		if(waitTimer_ <= 0) {
			isWaiting_ = false;
		}
		// 待機中は他の処理をしない
		return;
	}

	// 1行分の文字列を入れる変数
	string line;

	// コマンド実行ループ
	while(getline(enemyPopComands, line)) {
		// 1行分の文字列を文字列ストリームに変換
		stringstream line_stream(line);

		string word;
		// カンマ区切りで行の先頭文字列を取得
		getline(line_stream, word, ',');

		// "//"から始める行はコメント
		if(word.find("//") == 0) {
			// コメント行を飛ばす
			continue;
		}

		// POPコマンド
		if(word.find("POP") == 0) {
			// 敵の生成
			// x座標
			getline(line_stream, word, ',');
			float x = (float)atof(word.c_str());

			// y座標
			getline(line_stream, word, ',');
			float y = (float)atof(word.c_str());

			// z座標
			getline(line_stream, word, ',');
			float z = (float)atof(word.c_str());

			// 移動ベクトルの取得
			// 移動ベクトルX
			getline(line_stream, word, ',');
			float vx = (float)atof(word.c_str());

			// 移動ベクトルY
			getline(line_stream, word, ',');
			float vy = (float)atof(word.c_str());

			// 移動ベクトルZ
			getline(line_stream, word, ',');
			float vz = (float)atof(word.c_str());

			// 敵を発生させる
			Enemy* newEnemies = new Enemy();
			newEnemies->Initialize(modelEnemy_, &camera_, modelBullet_, player_);

			// プレイヤーのZ座標を取得して敵のZ座標に加算
			float playerZ = player_->GetWorldPosition().z + 5.0f;
			newEnemies->SetPosition(
				Vector3(x, y, playerZ + z)
			);
			newEnemies->SetMoveVector(Vector3(vx, vy, vz));

			enemies_.push_back(newEnemies);

			// デバッグ出力
			//OutputDebugStringA(("Enemy Spawned at: " + to_string(x) + "," + to_string(y) + "," + to_string(z) + "\n").c_str());
		}

		// WAITコマンド
		else if(word.find("WAIT") == 0) {
			getline(line_stream, word, ',');
			// 待ち時間
			int32_t waitFrame = atoi(word.c_str());

			// 待機開始
			isWaiting_ = true;

			// 待機タイマーをセット
			waitTimer_ = waitFrame;

			// ループを抜ける
			break;
		}
	}
}

// ロックオンしている敵を取得
std::list<LockOnTarget*> GameScene::FindLockOnTargets(const Ray& ray) {

	std::list<LockOnTarget*> targets;

	const float lockOnRange = 3.0f;

	// 敵を判定
	for(Enemy* enemy : enemies_) {
		CheckLockOnTarget(enemy, ray, targets, lockOnRange);
	}

	// ボスを判定
	if(boss_ != nullptr) {
		CheckLockOnTarget(boss_, ray, targets, lockOnRange);
	}

	return targets;
}

// 敵がロックオン対象かどうかを判定
bool GameScene::IsLockOnTarget(LockOnTarget* target) const {
	for(LockOnTarget* lockOnTarget : lockOnTargets_) {
		if(lockOnTarget == target) {
			return true;
		}
	}
	return false;
}

// ロックオン対象かどうかを判定してリストに追加
void GameScene::CheckLockOnTarget(
	LockOnTarget* target,
	const Ray& ray,
	std::list<LockOnTarget*>& targets,
	float lockOnRange) {

	// 死んでいる対象は無視
	if(target == nullptr || target->IsDead()) {
		return;
	}

	Vector3 targetPos = target->GetWorldPosition();

	// レイの始点から対象までのベクトル
	Vector3 toTarget = targetPos - ray.origin;

	// レイ方向に対して対象がどれくらい先にいるか
	float distance = Dot(toTarget, ray.direction);

	// カメラより後ろにいる対象は無視
	if(distance < 0.0f) {
		return;
	}

	// レイ上の最近点
	Vector3 closestPoint = ray.origin + ray.direction * distance;

	// レイから対象までの距離
	Vector3 difference = targetPos - closestPoint;

	float distanceFromRay = Length(difference);

	// 一定距離以内ならロックオン候補
	if(distanceFromRay <= lockOnRange) {
		targets.push_back(target);
	}
}

// 当たり判定処理
void GameScene::OnCollision() {
	// 判定対象AとBの座標
	Vector3 posA, posB;

	// 自機の弾リスト取得
	const std::list<PlayerBullet*>& playerBullets = player_->GetBullets();

#pragma region プレイヤーの弾と敵の当たり判定
	// 敵の弾とプレイヤーの当たり判定
	for(Enemy* enemy : enemies_) {

		// 敵の座標を取得
		posA = enemy->GetWorldPosition();

		// プレイヤーの弾を取得
		for(PlayerBullet* bullet : playerBullets) {

			// この弾のターゲットではない敵は無視
			if(bullet->GetTarget() != enemy) {
				continue;
			}

			// プレイヤーの弾の座標を取得
			posB = bullet->GetPosition();

			// 敵に弾が当たったか判定
			if(IsCollision(posA, enemy->GetRadius(), posB, bullet->GetRadius())) {

				// ---- 通常弾 ----
				bullet->OnCollision();
				enemy->OnCollision();

				// スコア加算
				score_ += 100;

				// ---- ヒット音の再生 ----
				Audio::GetInstance()->PlayWave(hitSoundHandle_, false, 0.5f);
			}
		}
	}
#pragma endregion

	// 敵の弾とプレイヤーの当たり判定
	for(Enemy* enemy : enemies_) {
		posA = player_->GetWorldPosition();

		// プレイヤーの弾の座標を取得
		for(EnemyBullet* enemyBullet : enemy->GetBullets()) {

			posB = enemyBullet->GetPosition();
			if(IsCollision(posA, player_->GetRadius(), posB, enemyBullet->GetRadius())) {

				// スコア減算
				if(score_ >= 100) {

					// プレイヤーが無敵中ならスコア減算しない
					if(player_->IsInvincible()) {
						continue;
					}

					score_ -= 100;
				}

				// ---- プレイヤー被弾音の再生 ----
				Audio::GetInstance()->PlayWave(damageSoundHandle_, false, 0.5f);

				// ---- 敵の弾 ----
				enemyBullet->OnCollision();
				player_->OnCollision();
			}
		}
	}

	// ボスとプレイヤーの弾の当たり判定
	if(boss_ != nullptr) {
		posA = boss_->GetWorldPosition();

		// プレイヤーの弾を取得
		for(PlayerBullet* bullet : playerBullets) {
			// プレイヤーの弾の座標を取得
			posB = bullet->GetPosition();
			// ボスに弾が当たったか判定
			if(IsCollision(posA, boss_->GetRadius(), posB, bullet->GetRadius())) {

				// ---- 通常弾 ----
				bullet->OnCollision();
				boss_->OnCollosion(30);

				// スコア加算
				score_ += 100;

				// ボスのロックオン状態を解除
				boss_->SetLockedOn(false);

				// ロックオン対象リストから削除
				lockOnTargets_.remove(boss_);

				// ボスのロックオンマークを削除
				lockOnMarks_.remove_if([this](LockOnMark* mark) {
					if(mark->GetTarget() == boss_) {
						delete mark;
						return true;
					}
					return false;
					});

				// ---- ヒット音の再生 ----
				Audio::GetInstance()->PlayWave(hitSoundHandle_, false, 0.5f);
			}
		}
	}
}

void GameScene::Draw() {

	// コマンドリストの取得
	DirectXCommon* dxCommon_ = DirectXCommon::GetInstance();
	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	// 3Dオブジェクト描画前処理
	Model::PreDraw();

	ground_->Draw();
	skydome_->Draw();

	player_->Draw();

	if(boss_ != nullptr) {
		// ボスの描画
		boss_->Draw();
	}

	for(Enemy* enemy : enemies_) {
		enemy->Draw();
	}

	for(LockOnMark* mark : lockOnMarks_) {
		mark->Draw();
	}

	// 3Dオブジェクト後処理
	Model::PostDraw();

	// UI描画前処理
	Sprite::PreDraw(commandList);

	// 数字描画
	drawNumber_->Draw();

	// エイムの描画
	aim_->Draw();

	// UI描画後処理
	Sprite::PostDraw();
}