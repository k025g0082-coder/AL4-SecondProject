#include "Bullet.h"

#include "Scene.h"

void Bullet::Initialize(Model* model, OwnerType ownerType, Vector3 position_, Vector3 velocity)
{
	/*
	　モデルはクローン（エンジンで個別に色を変えられないため・・）
	*/
	model_ = model->Clone();

	ownerType_ = ownerType;

	worldTransform.Initialize();
	worldTransform.translation_ = position_;

	velocity_ = velocity;
}

void Bullet::Update()
{
	model_->Update();

	// 角度で移動
	worldTransform.translation_ += velocity_;

	//　移動に合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);

}

void Bullet::Draw()
{
	/*
		シーンのカメラで（いまは）描画
	*/
	model_->Draw(*Scene::GetSceneCamera());
}

//
void Bullet::CollisionCharactor()
{
	// 削除フラグ
	isDelete_ = true;

	// 音とかエフェクト？
}
