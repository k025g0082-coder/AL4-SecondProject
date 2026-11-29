#include "Bullet.h"

#include "Scene.h"
#include "timer.h"

bool Bullet::isPause_ = false;

void Bullet::Initialize(Model* model, OwnerType ownerType, Vector3 position_, Vector3 velocity)
{
	/*
	　モデルはクローン（エンジンで個別に色を変えられないため・・）
	*/
	model_ = model->Clone();

	ownerType_ = ownerType;

	worldTransform.Initialize();
	worldTransform.translation_ = position_;

	aabb_.width_ = 0.5f;
	aabb_.height_ = 0.5f;

	// 小さめ
	worldTransform.scale_ = { 0.7f,0.7f,0.7f };

	velocity_ = velocity;
}

void Bullet::Update()
{
	model_->Update();

	/*
		もし停止中なら行列更新だけして帰る
	*/
	if (Bullet::GetPause()) {
		worldTransform.UpdateMatrix();
		return;
	}

	// 角度で移動
	worldTransform.translation_ += velocity_;


	// 進行方向(X, Z)からY軸の回転角を計算
	float angleY = std::atan2(velocity_.x, velocity_.z);

	// Y軸に反映
	worldTransform.rotation_.y = angleY + std::numbers::pi_v<float> / 2.0f;


	worldTransform.UpdateMatrix();

	//　移動に合わせて AABB更新
	aabb_.UpdatePosition(worldTransform.translation_);


	const float kLimitTime = 3.0f;

	/*
		もし一定時間で削除
	*/
	if (timer_ > kLimitTime) {
		isDelete_ = true;
	}
	timer_ += Timer::GetDeltaTime();
}

void Bullet::Draw()
{
	/*
		シーンのカメラで（いまは）描画
	*/
	model_->Draw(worldTransform,*Scene::GetSceneCamera());
}

//
void Bullet::CollisionCharactor()
{
	// 削除フラグ
	isDelete_ = true;

	// 音とかエフェクト？
}
