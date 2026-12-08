#include "Enemy.h"

#include "Timer.h"
#include "DebugLine.h"

#include "SoundManager.h"

#include "Field.h"


//
float Enemy::kSearchPlayerRange = 10.0f;

Player* Enemy::player_ = nullptr;
std::vector<std::unique_ptr<FieldObject>>* Enemy::walls_ = nullptr;

Vector3 Enemy::kEnemyGunPositionOffset_;
Vector2 Enemy::kEnemyHpBarPositionOffset_ = { -15.0f, -100.0f };


// ギミックの種類名
const char* Enemy::EnemyTypeName[(int)EnemyType::count] = {
	"RedEnemy"
};

void Enemy::BulletToPlayer(float bulletDistance, float bulletSpeed)
{
	/*
		弾発射
	*/

	// プレイヤーの方を向く
	//  敵からプレイヤーへ向かう方向ベクトルを計算
	Vector3 direction = player_->GetWorldTransform().translation_ - worldTransform.translation_;

	//  方向ベクトル(X, Z)からY軸の回転角度（ラジアン）を求めて代入.
	//   XZ軸なのは、Y軸を使っているからという超単純な理由
	worldTransform.rotation_.y = std::atan2(direction.x, direction.z) + std::numbers::pi_v<float> / 2.0f;// 座標系に合わせる

	/*
		弾放出
	*/
	bulletElapsedTimer += Timer::GetDeltaTime();


	// もし規定の間隔があいていたら珠放射
	if (bulletElapsedTimer >= bulletDistance) {

		Bullet(bulletSpeed);//

		bulletElapsedTimer -= bulletDistance;

		SoundManager::GetInstance()->Play("enemyShot");
	}

}

//
void Enemy::Bullet(float bulletSpeed) {
	//
	float kFront = 1.0f;

	/*
		敵ー＞プレイヤーに向けて打つ
	*/

	Vector3 direction = Normalize(player_->GetWorldTransform().translation_ - worldTransform.translation_);

	// 放出位置　プレイヤーよりすこし前
	Vector3 bulletPos = worldTransform.translation_ + direction * kFront;

	// 発射
	Field::AddBullet(
		Bullet::OwnerType::kEnemy,
		bulletPos,
		direction * bulletSpeed
	);
}

void Enemy::Initialize()
{
	model_->ChangeAnimeIndex((int)animePhase_);

	gunWorld_.Initialize();
	gunWorld_.parent_ = &worldTransform;// 回転時も同期させたいので親設定
	kEnemyGunPositionOffset_ = { 0,0,0.35f };

	// hpバー
	hpBarFront_.Initialize("resources/Textures/hpbar-front.png");
	hpBarBack_.Initialize("resources/Textures/hpbar-back.png");

	hpBarFront_.SetAnchor(Sprite::anchor::leftTop);
	hpBarBack_.SetAnchor(Sprite::anchor::Center);

	// 音
	SoundManager::GetInstance()->LoadFile("enemyShot", "resources/Sound/se/enemyShot.mp3");
	SoundManager::GetInstance()->LoadFile("enemyFind", "resources/Sound/se/enemyFind.mp3");
	SoundManager::GetInstance()->LoadFile("enemyDeath", "resources/Sound/se/enemyDeath.mp3");

}

void Enemy::Draw(Camera& camera)
{
	if (!isRespowned_) return;


	FieldObject::Draw(camera);

	// 発見時だけ銃を描画
	if (phase_ == Phase::kFinded) {

		gunModel_->Draw(gunWorld_, camera);
		
		// HPバー
		if (hp > 0) {
			hpBarBack_.Draw();
			hpBarFront_.Draw();
		}

	}

}

void Enemy::ChangePhaseInitialize()
{
	phase_ = phaseRequest_;
	phaseTimer_ = 0.0f;//

	switch (phase_) {
	case Phase::kFind:
		//

		break;
	case Phase::kFinded:
		// アイコンとか
		break;
	case Phase::kDeath:

		// デスアニメ初期化？
		animePhase_ = AnimePhase::kDeath;
		model_->ChangeAnimeIndex((int)AnimePhase::kDeath,false);

		SoundManager::GetInstance()->Play("enemyDeath");//

		break;
	}

	phaseRequest_ = Phase::kNone;

}

void Enemy::ChangePhaseRequest(Phase phase)
{
	phaseRequest_ = phase;
}



void Enemy::CollisionBullet()
{
	// damage
	hp--;

	if (hp <= 0 && phase_ != Phase::kDeath) {
		//
		ChangePhaseRequest(Phase::kDeath);
	}
}

void Enemy::BasePhaseUpdate()
{
	if (!isRespowned_) return;

	//
	FieldObject::Update();

	gunWorld_.UpdateMatrix();
	gunWorld_.translation_ = kEnemyGunPositionOffset_;


	// HPバー位置は、スクリーン座標の敵位置＋オフセット
	Vector3 position = {
		.x = Scene::GetSceneCamera()->WorldToScreen(worldTransform.translation_).x + kEnemyHpBarPositionOffset_.x,
		.y = Scene::GetSceneCamera()->WorldToScreen(worldTransform.translation_).y + kEnemyHpBarPositionOffset_.y,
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

	// 空中
	if (!collisionResult_.isGrounded) {
		velocity_.y -= kGravityAcceleration;
	}

	/* 重力加算 */
	worldTransform.translation_ += velocity_;

	/*
		もしPause中なら帰る (重力は更新する)
	*/
	if (FieldObject::GetPause()) {

		FieldObject::CollisionToAllBlock();
		return;
	}


	/*
		各フェーズの初期化
	*/
	if (phaseRequest_ != Phase::kNone) {
		ChangePhaseInitialize();
	}

	/*
		各フェーズ分岐
	*/
	switch (phase_) {

	case Phase::kFind:

		// 詮索

		break;
	case Phase::kFinded:

		/*
			近づくタイプの敵なら移動処理
		*/
		if (isFindApporoach_) {
			EnemyUpdateMode();
		}

		break;
	case Phase::kDeath:


		// デスアニメ更新

		const float kDeathTime = 1.0f;

		// 消滅
		if (phaseTimer_ > kDeathTime) {
			
			isDelete = true;

		}

		break;
	}

	// 加算
	phaseTimer_ += Timer::GetDeltaTime();



	//　1)　移動に合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);


	/*
		押し戻し判定 - この順番じゃないとバグる
	*/
	FieldObject::CollisionToAllBlock();

	//　2)　押し戻しに合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);

	// 地面についた
	if (collisionResult_.isGrounded) {
		velocity_.y = 0.0f;
	}

}

/*
	ステアリング行動によるプレイヤーの追跡

	敵から正面に３本触覚を伸ばす・・それがAABBに触れてれば左右どちらかに避ける力をつくる
	それを正面から向かっていく力に足す

*/
void Enemy::EnemyUpdateMode()
{
	if (!player_)return;

	Vector3& enemyPos = worldTransform.translation_;

	Vector3 diff;
	
	// 1. ターゲットへの基本方向（長さ1）
	diff = player_->GetWorldTransform().translation_ - enemyPos;
	diff.y = 0.0f; // 先に高さを消す

	Vector3 toTarget = Normalize(diff);


	// 2. 3本のセンサー（ヒゲ）の角度を作る（正面、左30度、右30度）
	float feelerLength = 2.5f; // ヒゲの長さ（壁のどれくらい手前から避け始めるか）
	float angleOffset = 30.0f * (3.14159f / 180.0f);

	Vector3 forward = toTarget;
	Vector3 leftFeeler = RotateY(forward, -angleOffset);
	Vector3 rightFeeler = RotateY(forward, +angleOffset);


	// 3. ヒゲが壁（AABB）に当たったら、逆方向へ押し返す力（avoidForce）を作る
	Vector3 avoidForce = { 0.0f, 0.0f, 0.0f };

	// 避ける力の強さ（1.0より大きくすると壁に突っ込まない）
	float avoidWeight = 1.5f; 

	/*
		3本ヒゲ各判定
	*/
	bool hitLeft = CheckRayHitAnyWall(Ray{ enemyPos, leftFeeler }, feelerLength);
	bool hitRight = CheckRayHitAnyWall(Ray{ enemyPos, rightFeeler }, feelerLength);
	bool hitFront = CheckRayHitAnyWall(Ray{ enemyPos, forward }, feelerLength * 0.8f);


	if (hitLeft) {
		avoidForce += RotateY(forward, +1.57f) * avoidWeight; // +90度（右）
	}
	if (hitRight) {
		avoidForce += RotateY(forward, -1.57f) * avoidWeight; // -90度（左）
	}
	// 左右のヒゲがどちらも当たっていない時だけ、正面のヒゲで右へ逃げる
	if (!hitLeft && !hitRight && hitFront) {
		avoidForce += RotateY(forward, +1.57f) * (avoidWeight * 1.5f);
	}


	// 4. 「ターゲットへ向かう力」と「避ける力」を合成して移動！
	diff = toTarget + avoidForce;
	diff.y = 0.0f;

	Vector3 finalDir = Normalize(diff);


	//
	enemyPos += finalDir * speed;
}


//
bool Enemy::CheckRayHitAnyWall(const Ray& ray, float maxDist)
{

	float distance = 0.0f;

	for (const auto& wall : *walls_) {

		if (IntersectRayAABB(ray, wall->GetAABB(), distance)) {
			// 「ヒゲの長さ（maxDist）」より手前で当たっていたら true！
			if (distance <= maxDist) {
				return true;
			}
		}
	}
	return false;
}

void Enemy::ImGuiView()
{
	FieldObject::ImGuiView();

#ifdef USE_IMGUI

	int v = static_cast<int>(respownType_);

	const char* typeName[] = {
		"初期化時",
		"プレイヤーが近づいたら"
	};
	if (ImGui::DragInt("リスポーンタイプ", &v, 0, static_cast<int>(RespownType::count) - 1)) {

		respownType_ = static_cast<RespownType>(v);

		// jsonに記録
		if (json_) {
			(*json_)["respownType"] = static_cast<int>(respownType_);
		}

	}
	ImGui::Text("%s", typeName[static_cast<int>(respownType_)]);
		
#endif


}

void Enemy::BaseImGuiView()
{

// 銃共通ｵﾌｾｯﾄ
#ifdef USE_IMGUI

	ImGui::DragFloat3("GunModelPositionOffset", &kEnemyGunPositionOffset_.x, 0.1f);
	ImGui::DragFloat2("HpBarPositionOffset", &kEnemyHpBarPositionOffset_.x, 0.1f);

#endif

}

void Enemy::FindPlayer()
{
	if (phase_ != Phase::kFind) {
		return;
	}

	// 発見
	phaseRequest_ = Phase::kFinded;


	SoundManager::GetInstance()->Play("enemyFind");//

}

Vector3 Enemy::RotateY(const Vector3& v, float rad)
{
	
	float c = std::cosf(rad);
	float s = std::sinf(rad);

	return {
		v.x * c + v.z * s,  // 新しいX
		v.y,                // 高さは変えないのでそのまま
		-v.x * s + v.z * c  // 新しいZ
	};
}


/*
	赤い敵
*/
void RedEnemy::Initialize()
{
	Enemy::Initialize();

	// 種類
	enemyType_ = EnemyType::kRedEnemy;

	// 赤い敵　初期化
	hpMax = 5;
	hp = hpMax;

	// 固定
	isFindApporoach_ = false;

}

void RedEnemy::Update()
{
	//
	Enemy::BasePhaseUpdate();


	// プレイヤーに弾打ち
	if (phase_ == Phase::kFinded) {

		// 弾打ち
		BulletToPlayer(0.5f);
	}

}

void RedEnemy::Draw(Camera& camera)
{

	//FieldObject::Draw();
	Enemy::Draw(camera);

	Vector4 color;

	// 見つかってたら
	if (phase_ == Phase::kFinded) {
		color = Vector4{ 1.0f,0,0,1.0f }; // 赤
	}
	else {
		color = Vector4{ 0,0,1.0f,1.0f }; // 青
	}

	// 索敵範囲　確認用
	DebugLine::DrawSphere(
		Sphere{
		.center = worldTransform.translation_,
		.radius = kSearchPlayerRange
		}, color, 10);

}
