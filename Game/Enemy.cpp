#include "Enemy.h"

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

	//　1)移動に合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);


	/*
		押し戻し判定 - この順番じゃないとバグる
	*/
	FieldObject::CollisionToAllBlock();

	//　2)押し戻しに合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);

	// 地面についた
	if (collisionResult_.isGrounded) {
		velocity_.y = 0.0f;
	}

}


/*
	赤い敵
*/
void RedEnemy::Initialize()
{
	// 赤い敵　初期化

	hpMax = 5;
	hp = hpMax;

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
}
