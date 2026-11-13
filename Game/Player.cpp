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
	// 赤
	model_->ModelColor({ 1.0f,1.0f,0,1.0f });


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

	float speed = 0.07f;
	Vector3 move{ 0,0,0 };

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
		動いた
	*/
	if (move.x != 0.0f || move.z != 0.0f) {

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
	// ジャンプ
	if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {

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
	if (magnitude < 0.1f) magnitude = 0;// 一定の大きさ未満は切り捨てる


	/*
		カメラから見て、指定されたターゲットの前方向を取る（　XZ(地面？) 基準　）
	*/
	Vector3 forward = CameraController::GetCamera().GetForward(worldTransform.translation_,Camera::ProjectionPlane::XZ);

	Vector3 right = {
		forward.z,
		0.0f,
		-forward.x
	};

	// 移動方向を合成
	Vector3 direction =
		right * leftStickVelocity.x +
		forward * leftStickVelocity.y;

	/* 移動 */
	worldTransform.translation_ += direction * (speed * magnitude);


	/*
	*    右スティックの視点操作は CameraControllerに書いているよ
	*/


	// 空中
	if (!collisionResult_.isGrounded) {
		velocity_.y -= kGravityAcceleration;	
	}

	// 移動
	worldTransform.translation_ += move;
	worldTransform.translation_ += velocity_;


	//　移動に合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);


	// 押し戻し、各判定
	CollisionToAllBlock();


	// 地面についた
	if (collisionResult_.isGrounded) {
		velocity_.y = 0.0f;
	}
}

void Player::Draw()
{
	// 共通
	GameObject::Draw();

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

/*
	弾と当たった
*/
void Player::CollisionBullet()
{
	//
}

void Player::ImGuiView()
{

	moveEmitParam.ImGuiView();
	//getEmitParam.ImGuiView();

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
}
