#include "Player.h"

#include "FieldGimmick.h"

#include "Editor.h"

#include "Input.h"
#include "Collision.h"

#include "SceneComponentLoader.h"

#include "EffectManager.h"
#include "ExampleEffect.h"

#include "timer.h"

#include "Field.h"

#include "CameraController.h"


void Player::Initialize()
{
	//
	beginPosition_ = worldTransform.translation_;


	model_->ChangeAnimeIndex((int)animePhase_);

	// 体力
	hpMax = 100;
	hp = hpMax;

	// hpバー
	hpBarFront_.Initialize("resources/Textures/playerHpbar-front.png");
	hpBarBack_.Initialize("resources/Textures/playerHpbar-back.png");

	hpBarFront_.SetAnchor(Sprite::anchor::leftTop);
	hpBarBack_.SetAnchor(Sprite::anchor::Center);


	gunWorld_.Initialize();
	gunWorld_.parent_ = &worldTransform;// 回転時も同期させたいので親設定
	gunPositionOffset_ = { 0,0,0.35f };


	// パーチクル用 - テキスチャ読込
	Particle::GetInstance()->RegionParticleModel("plane", "resources/Engine/plane.obj");
	Particle::GetInstance()->RegionParticleTexture("smoke", "resources/EffectTexture/smoke.png");

	//  パーチクル用 -　データ読込
	if (SceneComponentLoader::GetInstance()->Load("resources/Effect/ParticleProp.json")) {

		// ※注　ポインタ
		SceneComponentLoader* loder = SceneComponentLoader::GetInstance();




		// パーティクル
		loder->BeginGroup("particle");

		loder->Property("playerMoveEmit", moveEmitParam);
		loder->Property("playerGetEmit", getEmitParam);
		
		loder->EndGroup();

		/* 読込 */
		loder->LoadGroup("particle");
	}
}

void Player::Update()
{
	// 共通
	FieldObject::Update();

	/*
		死んでた場合すぐ帰る
	*/
	if (phase_ == Phase::kDeath)return;


	// HPバー位置は、オフセット
	Vector3 position = {
		.x = kHpBarPositionOffset_.x,
		.y = kHpBarPositionOffset_.y
	};

	//
	float ratio = static_cast<float>(hp) / static_cast<float>(hpMax);

	// 残り体力によってバー表示の割合を変える
	float w =
		static_cast<float>(hpBarFront_.GetImageWidth()) * ratio;

	hpBarFront_.SetTextureRect(0, 0, w, static_cast<float>(hpBarFront_.GetImageHeight()));

	/* 左上原点なぶん、真ん中に調整する */
	hpBarFront_.GetScreenTransform().translation_ = {
		position.x - (hpBarBack_.GetImageWidth() * 0.5f),
		position.y - (hpBarBack_.GetImageHeight() * 0.5f),
		0.0f
	};
	hpBarBack_.GetScreenTransform().translation_ = position;

	hpBarFront_.UpdateScreenTransform();
	hpBarBack_.UpdateScreenTransform();


	//
	gunWorld_.UpdateMatrix();
	gunWorld_.translation_ = gunPositionOffset_;

	// もしクリア時なら常にカメラ見る（めんどいからフェーズ分けん
	if (isClear_) {

		// かめらの方を向く
		Vector3 direction = Scene::GetSceneCamera()->GetWorldPosition() - worldTransform.translation_;

		//  方向ベクトル(X, Z)からY軸の回転角度（ラジアン）を求めて代入.
		//   XZ軸なのは、Y軸を使っているからという超単純な理由
		worldTransform.rotation_.y = std::atan2(direction.x, direction.z) + std::numbers::pi_v<float> / 2.0f;// 座標系に合わせる
	}


	/*
		もしPause中なら重力更新だけして帰る
	*/
	if (FieldObject::GetPause()) {

		// 空中
		if (!collisionResult_.isGrounded) {
			velocity_.y -= kGravityAcceleration;
		}

		// 移動
		worldTransform.translation_ += velocity_;

		// 押し戻し、各判定
		CollisionToAllBlock();

		return;
	}


	float speed = 0.07f;

	Vector3 move = { 0,0,0 };

	/* 左右 */
	if (Input::GetInstance()->PushKey(DIK_A)) {
		move.x -= speed;
	}
	if (Input::GetInstance()->PushKey(DIK_D)) {
		move.x += speed;
	}

	/* 奥 */
	if (Input::GetInstance()->PushKey(DIK_W)) {
		move.z += speed;
	}
	if (Input::GetInstance()->PushKey(DIK_S)) {
		move.z -= speed;
	}

	/*
		動いたらエフェクト出す
	*/
	if (move.x != 0.0f || move.z != 0.0f) {

		MoveVfxEmit();

	}

	


	///*
	//	おしてる間だけ、銃構え - 左SHIFT
	//*/
	//if (Input::GetInstance()->PushKey(DIK_LSHIFT)) {

	//	// 銃出す＆正面固定
	//	phase_ = Phase::kAim;
	//}
	//else {
	//	phase_ = Phase::kStill;
	//}

	////
	//if (phase_ == Phase::kAim) {
	//	
	//}
	



	/*
		ゲームパッドのA - ジャンプ
	*/
	if (Input::GetInstance()->TriggerKey(DIK_SPACE) ||
		Input::GetInstance()->TriggerButton(XINPUT_GAMEPAD_A)// ゲームパッドはA
		) {

		// 地面のとき
		if (collisionResult_.isGrounded) {
			velocity_.y += kJumpAcceleration;
		}
	}


	/* 
		ゲームパッドの左 - 移動
	*/
	leftStickVelocity = Input::GetInstance()->GetLeftStick();

	// 入力の大きさ
	float magnitude = std::sqrtf(
		leftStickVelocity.x * leftStickVelocity.x +
		leftStickVelocity.y * leftStickVelocity.y
	);

	// 1. 無条件でデッドゾーン処理（スティックに触っていなければ確実に 0 にする）
	if (magnitude < 0.1f) {
		magnitude = 0.0f;
	}

	// 2. スティックが0.1以上倒れていたらキー入力を上書き
	if (magnitude > 0.0f) {
		move.x = leftStickVelocity.x * speed;
		move.z = leftStickVelocity.y * speed;
	}

	/*
		カメラから見て、指定されたターゲットの前方向を取る（　XZ(地面？) 基準　）
	*/
	Vector3 forward = CameraController::GetCamera().GetForward(worldTransform.translation_, Camera::ProjectionPlane::XZ);

	Vector3 right = {
		forward.z,
		0.0f,
		-forward.x
	};

	// 移動方向を合成
	Vector3 direction =
		right * move.x +
		forward * move.z;


	// キーか、スティックが入ってたら
	bool isMoving = (move.x != 0.0f || move.z != 0.0f) || (magnitude > 0.1f);

	// アニメ切り替え
	if (isMoving) {
		
		walkTimer_ += Timer::GetDeltaTime();// ( チュートリアルの確認用に総時間をはかる )

		// 動いている
		if (animePhase_ != AnimePhase::kRun) {
			animePhase_ = AnimePhase::kRun;
			model_->ChangeAnimeIndex((int)AnimePhase::kRun);
		}

		// 運動量によって向き変え
		float angle = std::atan2(direction.x, direction.z);

		worldTransform.rotation_.y = angle + std::numbers::pi_v<float> / 2.0f;

	}
	else {

		// 動いてない
		if (animePhase_ != AnimePhase::kStill) {
			animePhase_ = AnimePhase::kStill;
			model_->ChangeAnimeIndex((int)AnimePhase::kStill);
		}
	}

	/* 移動 */
	worldTransform.translation_ += direction;


	/*
	*    右スティックの視点操作は CameraControllerに書いているよ
	*/


	// 空中
	if (!collisionResult_.isGrounded) {
		velocity_.y -= kGravityAcceleration;	
	}

	// 移動
	//worldTransform.translation_ += move;
	worldTransform.translation_ += velocity_;


	//　移動に合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);


	// 押し戻し、各判定
	CollisionToAllBlock();


	// 地面についた
	if (collisionResult_.isGrounded) {
		velocity_.y = 0.0f;
	}


	/*
		カメラの回転に合わせて自機回転(Follow)
	*/
	/*worldTransform.rotation_.y = Follow( worldTransform.rotation_.y,
		-CameraController::GetCamera().GetSpherical().phi, 2.5f, Timer::GetDeltaTime());*/



	/*
		正面に弾発射
	*/
	if (Input::GetInstance()->PushKey(DIK_E) ||
		Input::GetInstance()->PushButton(XINPUT_GAMEPAD_RIGHT_SHOULDER)// ゲームパッドはR
		) {

		//
		bulletElapsedTimer += Timer::GetDeltaTime();

		/*  
			もし規定の間隔があいていたら珠放射 
		*/
		if (bulletElapsedTimer >= emitDistance) {

			Bullet();//

			bulletElapsedTimer -= emitDistance;
		}

		
	}
}

void Player::Draw(Camera& camera)
{
	// 共通
	GameObject::Draw(camera);

	// 構え時だけ銃を描画
	if (phase_ == Phase::kAim) {
		gunModel_->Draw(gunWorld_, camera);
	}

	// HPバー
	if (hp > 0) {
		hpBarBack_.Draw();
		hpBarFront_.Draw();
	}
}

void Player::onCollisionToGimmick(FieldGimmick* gimmick,CollisionResult result)
{
	(void)result;
	uint32_t id = gimmick->GetSubId();

	switch ((FieldGimmick::GimmickType)id) {

		case FieldGimmick::GimmickType::kSwitch:
			// スイッチ当たった
			id;
		break;

	}

}

void Player::onCollisionToItem(FieldItem* item, CollisionResult result)
{
	(void)result;
	uint32_t id = item->GetSubId();

	switch ((FieldItem::ItemType)id) {

	case FieldItem::ItemType::kCoin:
		// コインに当たった

		// エフェクト
		Particle::GetInstance()->MakeNewParticle("plane", "symbol_02", worldTransform.translation_, 6, getEmitParam);

		break;

	}
}

void Player::ClearPhaseInitialize()
{
	// 
	isClear_ = true;

	// ループしない
	model_->ChangeAnimeIndex((int)AnimePhase::kClear,false);

	// 操作不能？はFieldObject::Pauseでやる
}

/*
	弾と当たった
*/
void Player::CollisionBullet()
{
	if (isMuteki_) return;
	if (phase_ == Phase::kDeath) return;

	hp--;

	// もし０以下で死
	if (hp <= 0) {

		phase_ = Phase::kDeath;
		model_->ChangeAnimeIndex((int)AnimePhase::kDeath,false);

	}
}

void Player::ImGuiView()
{
#ifdef USE_IMGUI

	moveEmitParam.ImGuiView();
	//getEmitParam.ImGuiView();

	static int anmIndex;

	if (ImGui::Button("無敵")) {
		isMuteki_ = !isMuteki_;
	}
	ImGui::SameLine();
	ImGui::Text("無敵状態：%s", isMuteki_ ? "ON" : "OFF");

	if (ImGui::DragInt("modelAnime", &anmIndex, 0)) {
		model_->ChangeAnimeIndex(anmIndex);
	}
	ImGui::DragInt("hp", &hp, 1,0,hpMax);
	ImGui::DragFloat3("GunModelPositionOffset", &gunPositionOffset_.x, 0.1f);
	ImGui::DragFloat2("kHpBarPositionOffset", &kHpBarPositionOffset_.x, 1.0f);

	if (ImGui::Button("Save")) {

		SceneComponentLoader* loder = SceneComponentLoader::GetInstance();

		// jsonに
		if (loder->SaveSwitchJson("resources/Effect/ParticleProp.json")) {

			/* 登録 */
			loder->SaveGroup("particle");

			// JSONファイルに保存する
			loder->Save("resources/Effect/ParticleProp.json");
		}
	}
	//
	//DemoFieldObject::ImGuiView();
#endif
}



/* 
	弾発射
*/
void Player::Bullet()
{
	// プレイヤーY軸回転から正面の方向ベクトルを取る
	Vector3 direction = {
		-std::cos(worldTransform.rotation_.y),
		0.0f,
		std::sin(worldTransform.rotation_.y)
	};


	float kFront = 1.0f;

	// 放出位置　プレイヤーよりすこし前
	Vector3 bulletPos = worldTransform.translation_ + direction * kFront;

	// 発射
	Field::AddBullet(
		Bullet::OwnerType::kPlayer,
		bulletPos,
		direction * kBulletSpeed
	);

}

/*
	ｴﾌｪｸﾄ錬成
*/
void Player::MoveVfxEmit()
{
	/* エフェクト用のプレイヤーの下ら辺を設定 */

		// 大きさはスケール基準
	float w = worldTransform.scale_.x;
	float h = worldTransform.scale_.y;
	float d = worldTransform.scale_.z;


	float footY = worldTransform.translation_.y - worldTransform.scale_.y / 2.0f;


	AABB frontAABB;

	frontAABB.min = {
			worldTransform.translation_.x - w / 2.0f,
			footY,
			worldTransform.translation_.z - d / 2.0f
	};

	frontAABB.max = {
		worldTransform.translation_.x + w / 2.0f,
		footY + h,
		worldTransform.translation_.z + d / 2.0f
	};

	float effectHeight = 0.1f;

	frontAABB.min.y = footY;
	frontAABB.max.y = footY + effectHeight;


	//
	emitElapsedTimer += Timer::GetDeltaTime();

	/*  動いたら一定間隔エミット */
	if (emitElapsedTimer >= emitDistance) {
		Particle::GetInstance()->MakeNewParticle("plane", "smoke", frontAABB, 1, moveEmitParam);
		emitElapsedTimer -= emitDistance;
	}
}
