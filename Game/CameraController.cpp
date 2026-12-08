#define NOMINMAX
#include "CameraController.h"
#include "Player.h"

#include "Easing.h"

#include "AABB.h"
#include "DebugLine.h"

#include "Input.h"

#include "PostEffectManager.h"

#include "Matrix.h"

#include "Camera.h"

//#include "Event.h"

#include "Timer.h"


#include "SceneComponentLoader.h"


#include <algorithm>


#include <random>

// クラスのメンバ
std::mt19937 randomEngine_{ std::random_device{}() };

// min ～ max の乱数を返す
float Random(float min, float max) {
	std::uniform_real_distribution<float> dist(min, max);
	return dist(randomEngine_);
}


CameraController::shake CameraController::shake_;
Camera CameraController::camera_;



Vector3 CameraController::targetPositionOffset_ = { 0, 3.9f, -9.0f };
Vector3 CameraController::targetRotateOffset_ = { 0,0,0 };

// ｼﾝｸﾞﾙﾄﾝ
CameraController* CameraController::GetInstance()
{
	static CameraController instance;
	return &instance;
}

void CameraController::Initialize() {
	
	camera_.Initialize();

	// フィールド - データ読込
	if (SceneComponentLoader::GetInstance()->Load("resources/Scene/Field/field.json")) {

		// ※注　ポインタ
		SceneComponentLoader* loder = SceneComponentLoader::GetInstance();

		// ===
		loder->BeginGroup("Camera");

		loder->Property("spherical-radius", camera_.GetSpherical().radius);
		loder->Property("spherical-phi", camera_.GetSpherical().phi);
		loder->Property("spherical-theta", camera_.GetSpherical().theta);

		loder->EndGroup();

		/* 読込 */
		loder->LoadGroup("Camera");
	}
};
void CameraController::Update() {

	static Vector2 rightStickVelocity;
	float magnitude;
	
	// 右スティックの加減(小さいほど弱くなる)
	float kAdjust = 0.035f;

	// キーの加減
	float kKeyAdjust = 0.65f;

	float move = 0.0f;

	// Y軸の最低の制限
	float kLimitFallY = -10.0f;

	// モード別の通常処理
	switch (mode_) {

	case CameraMode::kFollow:
		
		if (!target_) break;


		targetPosition_ = target_->GetWorldTransform().translation_;

		cameraPosition_.x = Follow(cameraPosition_.x, targetPosition_.x, interpolationRate_, Timer::GetDeltaTime());
		cameraPosition_.y = Follow(cameraPosition_.y, targetPosition_.y, interpolationRate_, Timer::GetDeltaTime());
		cameraPosition_.z = Follow(cameraPosition_.z, targetPosition_.z, interpolationRate_, Timer::GetDeltaTime());

	
		cameraPosition_.y = std::max(cameraPosition_.y, kLimitFallY);


		camera_.SetCameraMode(Camera::Mode::kSpherical);
		camera_.SetSphericalCamera(cameraPosition_, 9.0f);


		move = 0.0f;

		// キーの場合 - J,Kキー
		if (Input::GetInstance()->PushKey(DIK_J)) move = kKeyAdjust;
		if (Input::GetInstance()->PushKey(DIK_K)) move = -kKeyAdjust;

		/*
			ゲームパッドの右 - 視点を回転
		*/
		rightStickVelocity = Input::GetInstance()->GetRightStick();

		// 入力の大きさ
		magnitude = std::sqrtf(
			rightStickVelocity.x * rightStickVelocity.x +
			rightStickVelocity.y * rightStickVelocity.y
		);
		if (magnitude < 0.1f) magnitude = 0;// 一定の大きさ未満は切り捨てる

		// スティックの場合
		if (magnitude > 0.0f) {
			move = (-rightStickVelocity.x * magnitude);
		}

		/* 
			動いてたら
		*/
		if (move != 0.0f) {
			
			movingTimer_ += Timer::GetDeltaTime();

			// ｘの大きさによってphi変更
			camera_.GetSpherical().phi +=  move * kAdjust;
		}

		break;

	case CameraMode::kOtherCameraTransion:
		// 

		break;

	}

	//
	camera_.Update();


	shake_.Update();

	if (shake_.isShake_) {

		// シェイク計算を加算
		camera_.GetWorldTransform().rotation_ += shake_.GetShakeOffsetRotation();

		//
		camera_.UpdateMatrix();
	}

	// 行列更新
	//if (mode_ != CameraMode::kEvent) {
		//camera_.UpdateMatrix();
	//}


#ifdef USE_IMGUI

	if (target_) {
		ImGui::DragFloat3("targetPlayerPos", &target_->GetWorldTransform().translation_.x, 0.1f);
	}

	ImGui::DragFloat3("cameraPlayerOffset", &targetPositionOffset_.x, 0.1f);


	camera_.SphericalImGuiView();


	if (ImGui::Button("save")) {

		SceneComponentLoader* loder = SceneComponentLoader::GetInstance();

		// jsonに
		if (loder->SaveSwitchJson("resources/Scene/Field/field.json")) {

			loder->SaveGroup("Camera");

			// JSONファイルに保存する
			loder->Save("resources/Scene/Field/field.json");
		}
	}

	ImGui::DragFloat3(
		"DebugCamera",
		&camera_.GetWorldTransform().translation_.x,
		0.1f
	);

	ImGui::DragFloat("look_kInterpolationRate", &interpolationRate_, 0.1f);

	ImGui::Separator();

	if (ImGui::Button("shake")) {
		shake_.Shake(camera_.GetWorldTransform().rotation_, shTime, shFreq, shAmp);
	}

	ImGui::DragFloat("shTim", &shTime, 0.1f);
	ImGui::DragFloat("shAmp", &shAmp, 0.1f);
	ImGui::DragFloat("shFreq", &shFreq, 0.1f);

#endif

}

void CameraController::Draw() {


	DebugLine::SetCamera(&camera_);


	// あれば
}




void CameraController::Reset() {

	// モードはフォロー
	mode_ = CameraMode::kFollow;

	//　球面座標がメインなのでそれへ
	camera_.SetCameraMode(Camera::Mode::kSpherical);


	////　追従体調のワールド作成
	//const WorldTransform& targetWorldTransform = target_->GetWorldTransform();
	//
	//// 追従対象とオフセットからのカメラの座標計算
	//camera_.GetWorldTransform().translation_.x = targetWorldTransform.translation_.x + targetPositionOffset_.x;
	//camera_.GetWorldTransform().translation_.y = targetWorldTransform.translation_.y + targetPositionOffset_.y;
	//camera_.GetWorldTransform().translation_.z = targetWorldTransform.translation_.z + targetPositionOffset_.z;
}

void CameraController::ShakeUpdate()
{
	shake_.Update();
}

void CameraController::CameraShake(
	Vector3 baseRot,
	float time,
	float amplitude,
	float freq)
{
	shake_.Shake(baseRot, time, freq, amplitude);
}
void CameraController::shake::Shake(Vector3 v, float t, float f, float amp)
{

	isShake_ = true;
	elapsedTimer_ = 0.0f;
	baseRotate_ = v;

	shakeTime = t;
	freq_ = f;
	amplitude_ = amp;
	sAmplitude_ = amp;

	// 回転X
	freqX_ = Random(8.0f, 20.0f);
	amplitudeX_ = Random(0.02f, 0.12f);

	// 回転Y
	freqY_ = Random(8.0f, 20.0f);
	amplitudeY_ = Random(0.02f, 0.12f);

	// 回転Z
	freqZ_ = Random(8.0f, 20.0f);
	amplitudeZ_ = Random(0.02f, 0.12f);

}
void CameraController::shake::Update() {


	elapsedTimer_ += Timer::GetDeltaTime();
	
	if (elapsedTimer_ > shakeTime) {
		isShake_ = false;
		elapsedTimer_ = 0;

	}


	const float decay = 5.0f;

	// 時間が経つにつれ値が徐々に小さくなる
	float decayFactor = std::exp(-decay * elapsedTimer_);

	//    減衰付きサイン波シェイク
	///*  sin(時間 × 周波数 + Base) * 振れ幅

	float x = std::sin(elapsedTimer_ * freqX_ + baseRotate_.x) * amplitudeX_ * decayFactor;
	float y = std::sin(elapsedTimer_ * freqY_ + baseRotate_.y) * amplitudeY_ * decayFactor;
	float z = std::sin(elapsedTimer_ * freqZ_ + baseRotate_.z) * amplitudeZ_ * decayFactor;

	offset_ = { x, y, z };
}

// パーリンノイズをつかったシェイク（挫折）

//
//void CameraController::shake::Update()
//{
//	if (!isShake_) return;
//
//	elapsedTimer_ += Timer::GetDeltaTime();
//
//
//	//// 0.0～1.0 のノイズを -1.0～1.0 に変換する補助ラムダ
//	auto GetNormalizedNoise = [&](float x, float y) {
//		float n = static_cast<float>(perlin_.noise2D(x, y));
//		return n * 2.0f - 1.0f; // -1.0 〜 1.0 にマッピング
//		};
//
//
//	//// -1～1 のノイズ生成 (１００とかは、適当なオフセットの値)
//	float noiseX = GetNormalizedNoise(elapsedTimer_ * freq_,0);
//	float noiseY = GetNormalizedNoise(elapsedTimer_ * freq_,100.0f);
//	float noiseZ = GetNormalizedNoise(elapsedTimer_ * freq_,200.0f);
//
//	// 揺れ幅は減算していく
//	float t = std::clamp(elapsedTimer_ / shakeTime, 0.0f, 1.0f); // 1.0を超えないようclamp
//	amplitude_ = lerp(sAmplitude_, 0, t);
//
//	/* 計算 */
//	result_ = {
//		 noiseX * amplitude_,
//		 noiseY * amplitude_,
//		 noiseZ * amplitude_,
//	};
//
//	// もし規定時間なら
//	if (elapsedTimer_ >= shakeTime) {
//		isShake_ = false;
//		elapsedTimer_ = 0;
//	}
//
//}
