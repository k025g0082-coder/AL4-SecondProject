#include "Bomb.h"
#include "Timer.h"

#include "EffekseerManager.h"
#include "CameraController.h"

#include "SoundManager.h"

#include "Scene.h"

#include "UIManager.h"


const float Bomb::kBombRadius = 5.0f;
Vector2 Bomb::kSpeechOffsetPosition_;

void Bomb::Initialize(Model* model, Vector3 throwPosition, Vector3 throwVelocity, Vector3 throwGravity)
{
	model_ = model;

	worldTransform_.Initialize();
	worldTransform_.translation_ = throwPosition;
	worldTransform_.scale_ = { 2.0f,2.0f,2.0f };// ちょいデカく

	aabb_.width_  = 2.0f;
	aabb_.height_ = 2.0f;
	aabb_.depth_  = 2.0f;

	throwStartPos_ = throwPosition;
	throwVelocity_ = throwVelocity;
	throwGravity_ = throwGravity;

	// 音
	SoundManager::GetInstance()->LoadFile("bomb", "resources/Sound/se/bomb.mp3");
	SoundManager::GetInstance()->LoadFile("nicePop", "resources/Sound/se/nicePop.mp3");
}

void Bomb::Update()
{

	// 投げられた方へ移動
	elapsedTime_ += Timer::GetDeltaTime();


	// GetCurvePoints とまったく同じ式
	worldTransform_.translation_ =
		throwStartPos_ + (throwVelocity_ * elapsedTime_) + (throwGravity_ * 0.5f * elapsedTime_ * elapsedTime_);

	// くるくる
	worldTransform_.rotation_.x += 0.04f;
	worldTransform_.rotation_.y -= 0.08f;
	worldTransform_.rotation_.z -= 0.12f;


	worldTransform_.UpdateMatrix();
	aabb_.UpdatePosition(worldTransform_.translation_);


/*
	* 
	* 
		こっから意味ないので注意！　Bombの削除が先走って意味ない。FieldとかでListで管理しとくべきでした！！！
	*
	*
*/

	// もし「ないす」吹き出し出てた場合
	if (niceUIElement_) {

		// アニメ終了
		if (!niceUIElement_->IsPlayingAnimation("pop")) {

			niceUIElement_->Delete();// 消す

		}

	}
}

void Bomb::Draw(Camera& camera)
{
	model_->Draw(worldTransform_, camera);
}

/*
	爆破した際
*/
void Bomb::ProcessBomb()
{
	// エフェクト再生
	EffekseerManager::GetInstance()->GetInstance()->Play("bomb", worldTransform_.translation_);

	// カメラグラグラ
	CameraController::GetInstance()->CameraShake( Vector3{0.0f,0.0,0.0f}, 1.0f, 1.0f );

	// 音
	SoundManager::GetInstance()->Play("bomb");

	isDelete_ = true;



}

void Bomb::PopNiceSpeech()
{
	// 生成
	niceUIElement_= UIManager::AddUIElement("UI", "bombPopSpeech");

	// 位置設定 - ボムの上らへん
	Vector2 screenPos = Scene::GetSceneCamera()->WorldToScreen(worldTransform_.translation_);

	//
	Vector2 popPos = {
		.x = screenPos.x + kSpeechOffsetPosition_.x,
		.y = screenPos.y + kSpeechOffsetPosition_.y
	};
	

	// ちらつかないはずです
	niceUIElement_->SetPosition(popPos);

	// 子もまとめて共通アニメ名で再生
	niceUIElement_->PlayAnimation("pop", true);


	// 音
	SoundManager::GetInstance()->Play("nicePop");

}

void Bomb::ImGuiView()
{
#ifdef USE_IMGUI
	//...
#endif
}
