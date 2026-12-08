#include "Player.h"

#include "FieldGimmick.h"

#include "Editor.h"

#include "Input.h"
#include "Collision.h"

#include "SceneComponentLoader.h"
#include "SoundManager.h"

#include "DebugLine.h"

#include "EffectManager.h"
#include "ExampleEffect.h"

#include "timer.h"

#include "Field.h"

#include "CameraController.h"

bool Player::isBombGet_ = false;

void Player::Initialize()
{
	//
	throwSphereModel_ = Model::CreateOBJ("resources/Models/playerThrow/throwSphere.obj");

	// World初期化
	for (int i = 0; i < kMaxCurveSteps / kCurveDrawStep; i++)
	{
		WorldTransform& world = throwSphereWorld_.emplace_back();

		world.Initialize();
	}

	// 爆弾
	bombSprite_.Initialize("resources/Textures/bomb.png");

	for (int i = 0; i < kBombCountMax; i++)
	{
		ScreenTransform& screen = bombScreenTransforms_.emplace_back();
		screen.Initialize();
	}	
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

	// 音
	SoundManager::GetInstance()->LoadFile("playerJump", "resources/Sound/se/playerJump.mp3");
	SoundManager::GetInstance()->LoadFile("playerMove", "resources/Sound/se/playerMove.mp3");
	SoundManager::GetInstance()->LoadFile("playerShot", "resources/Sound/se/playerShot.mp3");

	SoundManager::GetInstance()->LoadFile("bombSet", "resources/Sound/se/bombSet.mp3");
	SoundManager::GetInstance()->LoadFile("bombCursor", "resources/Sound/se/bombCursor.mp3");
	SoundManager::GetInstance()->LoadFile("bombThrow", "resources/Sound/se/bombThrow.mp3");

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

	bombSprite_.UpdateScreenTransform();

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

	/*
		ゲームパッドのA - ジャンプ
	*/
	if (Input::GetInstance()->TriggerKey(DIK_SPACE) ||
		Input::GetInstance()->TriggerButton(XINPUT_GAMEPAD_A)// ゲームパッドはA
		) {

		// 地面のとき
		if (collisionResult_.isGrounded) {

			velocity_.y += kJumpAcceleration;

			SoundManager::GetInstance()->Play("playerJump");//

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

		// 動いた瞬間
		if (!isPrevMoving && isMoving) {

			// ヨチヨチ効果音ループ再生で開始.
			SoundManager::GetInstance()->Play("playerMove");
			SoundManager::GetInstance()->SetSoundLoop("playerMove");

		}
	}
	else {

		// 止まった主なkん
		if (isPrevMoving && !isMoving) {

			SoundManager::GetInstance()->StopSound("playerMove");

		};

		// 動いてない
		if (animePhase_ != AnimePhase::kStill) {
			animePhase_ = AnimePhase::kStill;
			model_->ChangeAnimeIndex((int)AnimePhase::kStill);
		}
	}
	isPrevMoving = isMoving;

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
		正面に爆弾投げ

		キー・・SHIFT　＋　JKLIで横縦調整、離して投げる
		ｺﾝﾄﾛｰﾗ・・Lボタン　＋　右スティックｘ、ｙで調整、投げる

	*/
	const float kThrowDirectionSpeed = 0.001f;
	const float kThrowPowerSpeed = 0.1f;

	if (Input::GetInstance()->PushKey(DIK_LSHIFT) ||
		Input::GetInstance()->PushButton(XINPUT_GAMEPAD_LEFT_SHOULDER)// ゲームパッドはL
		)
	{
		// スティックから投げる方向を貰う

		isThrowing_ = true;

		Vector2 velosity;

		// まずは右スティックを取得
		velosity = GetStickVelocity();

		// 入力の大きさ
		magnitude = std::sqrtf(
			velosity.x * velosity.x +
			velosity.y * velosity.y
		);
		if (magnitude < 0.1f) magnitude = 0;// 一定の大きさ未満は切り捨てる


		// 右スティック入力が入ってなかったら
		if (magnitude == 0) {
			velosity = GetKeyVelocity();// 代わりにキー入力
		}

		/*
			キーかスティック押してる間だけ一定間隔でカーソル音
		*/
		const float kBombCursorDistance = 0.1f;

		if (magnitude >= 0.1f || (velocity_.x != 0.0f && velocity_.y != 0.0f)) {

			if (bombCursorElapsedTimer_ > kBombCursorDistance) {
				bombCursorElapsedTimer_ -= kBombCursorDistance;
				SoundManager::GetInstance()->Play("bombCursor");//
			}

			bombCursorElapsedTimer_ += Timer::GetDeltaTime();
		}


		// 投げる角度を得る
		targetDirection_ = GetThrowDirection(velosity);


		// 補完
		currentThrowVelocity_ = Follow(currentThrowVelocity_, targetDirection_, 10.1f, Timer::GetDeltaTime());


		float groundY = -1.0f;// 地面Y（フィールドによって変わる？）

		// 曲線情報にある点の取得
		throwPoints_ = GetCurvePoints(
			worldTransform.translation_ + throwOffsetPosition_,
			currentThrowVelocity_,
			throwGravity_,
			groundY, 0.05f,
			kMaxCurveSteps
		);
	}
	else {
		isThrowing_ = false;
	}

	// 離された
	if (Input::GetInstance()->ReleaseKey(DIK_LSHIFT) ||
		Input::GetInstance()->ReleaseButton(XINPUT_GAMEPAD_LEFT_SHOULDER)// ゲームパッドはL
		)
	{
		/*
			予測された軌道で、爆弾錬成
		*/
		if (bombCount_ > 0) {

			Field::AddBomb(
				worldTransform.translation_ + throwOffsetPosition_,
				currentThrowVelocity_,
				throwGravity_
			);

			bombCount_--;

			SoundManager::GetInstance()->Play("bombThrow");//
		}
	}

	// 押された瞬間
	if (Input::GetInstance()->TriggerKey(DIK_LSHIFT) ||
		Input::GetInstance()->TriggerButton(XINPUT_GAMEPAD_LEFT_SHOULDER)// ゲームパッドはL
		)
	{
		SoundManager::GetInstance()->Play("bombSet");//
	}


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
			
			SoundManager::GetInstance()->Play("playerShot");//
		}

		
	}

	// 爆弾
	for (int i = 0; i < kBombCountMax; i++)
	{
		ScreenTransform& screen = bombScreenTransforms_.at(i);

		screen.translation_ = {
			.x = kBombIconBeginPosition_.x + (float)i * kBombIconMargin_,
			.y = kBombIconBeginPosition_.y
		};

		screen.UpdateMatrix();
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
	
	// 曲線描画
	DrawCurve(throwPoints_);

	// HPバー
	if (hp > 0) {
		hpBarBack_.Draw();
		hpBarFront_.Draw();
	}

	// 爆弾 - 所持数だけ描画させる
	for (int i = 0; i < bombCount_; i++)
	{
		bombSprite_.Draw(bombScreenTransforms_.at(i));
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
	ImGui::Separator();
	ImGui::DragFloat("throwPower", &throwBasePower, 1.0f);
	ImGui::DragFloat("throwUpwardForce", &throwBaseUpwardForce, 1.0f);
	ImGui::DragFloat3("throwOffsetPosition", &throwOffsetPosition_.x, 0.1f);
	ImGui::DragFloat3("throwGravity_", &throwGravity_.x, 0.1f);
	ImGui::Separator();
	ImGui::DragFloat3("BombIconBeginPosition", &kBombIconBeginPosition_.x, 0.1f);
	ImGui::DragFloat("kBombIconMargin", &kBombIconMargin_, 1.0f);

	if (ImGui::Button("ボムゲット")) {
		AddBombCount();
	}
	ImGui::SameLine();
	ImGui::DragFloat2("ボムオフセット", &Bomb::kSpeechOffsetPosition_.x, 0.1f);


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
	== X軸 - 角度 ==

	０）右スティックの移動量ゲット
	１）プレイヤーの前方向とる
	２）前方向に、右スティックのX成分のみを右方向を掛けて向きを計算

	== Y軸 - 飛ばす高さ、深さ ==

	０）ベース（傾けてない時）のに,倍率をそれぞれかけて求める
	１）

*/
Vector3 Player::GetThrowDirection(Vector2 velosity)
{
	/*
		X軸 - 角度
	*/

	// 前方向
	Vector3 forward = -Vector3{
		worldTransform.matWorld_.m[0][0],
		worldTransform.matWorld_.m[0][1],
		worldTransform.matWorld_.m[0][2],
	};

	// 右方向
	Vector3 right = {
		forward.z,
		0.0f,
		-forward.x
	};

	/*
		投げる方向
	*/
	float kStickAmp = 2.0f;// 投げる方向の最大の幅。倍率

	Vector3 direction = Normalize(forward + (right * velosity.x * kStickAmp));
	

	/*
		Y軸 - 飛ばす高さ、深さ
	*/
	float kStickThrowPowerAmp = 3.0f;			// 投げる力の最大の幅。倍率
	float kStickThrowUpwardForceAmp = 2.0f;		// 投げる力の最大の幅。倍率

	//
	float throwPower	   = throwBasePower + velosity.y * kStickThrowPowerAmp;
	float throwUpwardForce = throwBaseUpwardForce + velosity.y * kStickThrowUpwardForceAmp;


	// 最終的な投げる方向
	Vector3 Dir = (direction * throwPower) + Vector3{ 0.0f, throwUpwardForce, 0.0f };


	return Dir;
}


Vector2 Player::GetKeyVelocity()
{
	auto input = Input::GetInstance();

	// 毎フレーム 0.0f（ニュートラル）で初期化 ＝ 離したら自動で戻る
	float keyX = 0.0f;
	float keyY = 0.0f;

	if (input->PushKey(DIK_RIGHT)) { keyX += 1.0f; }
	if (input->PushKey(DIK_LEFT)) { keyX -= 1.0f; }

	if (input->PushKey(DIK_UP)) { keyY += 1.0f; }
	if (input->PushKey(DIK_DOWN)) { keyY -= 1.0f; }

	// 斜め押しのため正規化
	Vector2 stick = { keyX, keyY };

	if (Length(stick) > 1.0f) {
		stick = Normalize(stick);
	}

	return stick;
}

std::vector<Vector3> Player::GetCurvePoints(const Vector3& startPos, const Vector3& velocity, const Vector3& gravity, float groundY, float timeStep, int maxSteps)
{

	std::vector<Vector3> linePoints;
	linePoints.reserve(maxSteps); // メモリ再確保を防いで高速化

	for (int i = 0; i < maxSteps; ++i) {
		float t = i * timeStep;

		// t秒後の座標を計算
		Vector3 pos = startPos + (velocity * t) + (gravity * 0.5f * t * t);
		linePoints.push_back(pos);

		// 地面に到達したら計算終了（最初のフレーム i=0 は無視する）
		if (i > 0  && pos.y <= groundY) {
			break;
		}
	}

	return linePoints;
	
}

void Player::DrawCurve(const std::vector<Vector3>& points)
{
	
	// DebugLine描画
	for (size_t i = 0; i + 1 < points.size(); ++i)
		{

		auto point     = points[i];
		auto nextPoint = points[i + 1];

		// [0]->[1] , [1]->[2]..と線を引く
		DebugLine::GetInstance()->AddLine(
			point,
			nextPoint,
			Vector4{ 1.0f,0,0,1.0f }//	赤
		);
	}
	
	if (!isThrowing_) return;

	// 0番目（プレイヤーの体の中）は飛ばし、3個おきに間引いて配置する
	const size_t step = kCurveDrawStep;
	size_t modelIndex = 0;

	for (size_t i = step; i < points.size(); i += step)
	{
		WorldTransform& world = throwSphereWorld_.at(modelIndex);

		// 座標をセットして行列更新（使い回せる1個のWorldTransformでOK）
		world.translation_ = points[i];
		world.scale_ = { 0.5f,0.5f,0.5f };// 調整

		world.UpdateMatrix();

		// モデル描画
		throwSphereModel_->Draw(world, *Scene::GetSceneCamera());
		modelIndex++;
	}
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
