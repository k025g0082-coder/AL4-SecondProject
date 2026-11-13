#include "Enemy.h"

#include "DebugLine.h"

//
float Enemy::kSearchPlayerRange = 10.0f;

Player* Enemy::player_ = nullptr;
std::vector<std::unique_ptr<FieldObject>>* Enemy::walls_ = nullptr;

// ギミックの種類名
const char* Enemy::EnemyTypeName[(int)EnemyType::count] = {
	"RedEnemy"
};

void Enemy::CollisionBullet()
{
	//	死んだときの挙動
}

void Enemy::EnemyUpdate()
{
	// 空中
	if (!collisionResult_.isGrounded) {
		velocity_.y -= kGravityAcceleration;
	}

	/* 重力加算 */
	worldTransform.translation_ += velocity_;

	/*
		もし見つかっていた場合、近づくタイプの敵なら移動処理
	*/
	if (isFindPlayer_ && isFindApporoach_) {
		EnemyUpdateMode();
	}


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

void Enemy::FindPlayer()
{
	if (isFindPlayer_) return;// 保険

	isFindPlayer_ = true;

	// なんか　エフェクトとかアイコン？音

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
	// 赤い敵　初期化

	hpMax = 5;
	hp = hpMax;

	// 固定
	isFindApporoach_ = false;

}

void RedEnemy::Update()
{
	FieldObject::Update();

	// 敵・・
	// 
	// ・プレイヤーに近寄ったり
	// ・詮索内ならプレイヤーに撃つ
	// ・
	
	// 重力
	Enemy::EnemyUpdate();

	
}

void RedEnemy::Draw()
{

	FieldObject::Draw();

	Vector4 color;
	if (isFindPlayer_) {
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
