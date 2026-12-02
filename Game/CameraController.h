#pragma once

#include "Vector.h"
#include "Camera.h"

#include "AABB.h"

// 前方宣言
class Player;

// カメラ制御
class CameraController {
public:

	// ｼﾝｸﾞﾙﾄﾝ
	static CameraController* GetInstance();


	void Initialize();
	void Update();
	void Draw();

	// セッター
	void SetTarget(Player* target) { target_ = target; }


	void Reset();

	static Camera& GetCamera() { return camera_; }


	/// <summary>
	/// ターゲットとのFollowの設定
	/// </summary>
	/// <param name="positionOffset">座標</param>
	/// <param name="rotateOffset">回転</param>
	static void SetFollowTargetOffset(Vector3 positionOffset, Vector3 rotateOffset) {
		targetPositionOffset_ = positionOffset;
		targetRotateOffset_ = rotateOffset;
	}

	/// <summary>
	/// ターゲットとのFollowの設定(Spherical時)
	/// </summary>
	/// <param name="radius">距離</param>
	/// <param name="phi">方位角</param>
	/// <param name="theta">仰角</param>
	static void SetFollowTargetSpherical(float radius,float phi,float theta) {
		camera_.GetSpherical().radius = radius;
		camera_.GetSpherical().phi = phi;
		camera_.GetSpherical().theta = theta;
	}


	// カメラモード
	enum class CameraMode {

		kFollow, // 追従
		kOtherCameraTransion, // トランジョン用

	};

	/// <summary>
	/// 他カメラ補間開始。補間終了後はそのまま何もしないモードになる（ラッパー関数）
	/// </summary>
	void SetOtherTransionCamera(const Vector3& targetPos, const Vector3& targetRot, float duration, EasingType type) {

		// 補完用モードに（といっても何もしないモード）
		mode_ = CameraMode::kOtherCameraTransion;

		//
		camera_.SetOtherTransionCamera(targetPos, targetRot, duration, type);

	}

	// 他カメラ補間が完了したか。
	const bool& IsOtherCameraTransitioning() const {
		return camera_.IsOtherCameraTransitioning();
	}

	void SetMode(CameraMode mode) {mode_ = mode;}
	CameraMode GetMode() const { return mode_; }


	// ぐらぐら初期化　ベースの回転　グラグラする時間と幅
	static void CameraShake(Vector3 baseRot, float time, float amplitude, float freq = 1.0f);


	const float& GetMovingTimer() const { return movingTimer_; }
private:


	
	// モード設定
	CameraMode mode_ = CameraMode::kFollow;


	// 　カメラ
	static Camera camera_;

	// 追従ターゲット
	Player* target_ = nullptr;

	// 追従対象とカメラの座標の差(オフセット）
	static Vector3 targetPositionOffset_;
	static Vector3 targetRotateOffset_;

	// カメラ座標
	Vector3 cameraPosition_ = {};

	// カメラの目標座標
	Vector3 targetPosition_ = {};

	float movingTimer_ = 0.0f;


	// 座標補完割合
	static inline float interpolationRate_ = 4.5f;

	// 速度掛け算
	static inline const float kVelocityBias = 1.0f;


	/* シェイク */
	void ShakeUpdate();

	
	/* シェイクをまとめた */
	struct shake {

		float elapsedTimer_ = 0.0f;

		float shakeTime = 1.0f;
		float freq_ = 0.0f;	     // 揺れる速さ
		float amplitude_ = 0.0f; // 揺れ幅

		float sAmplitude_ = 0.0f;

		Vector3 baseRotate_;
		Vector3 offset_;


		bool isShake_ = false;


		// 回転X
		float freqX_;
		float amplitudeX_;

		// 回転Y
		float freqY_;
		float amplitudeY_;

		// 回転Z
		float freqZ_;
		float amplitudeZ_;


		void Shake(Vector3 v, float t, float f, float amp);

		void Update();

		/* 最終的nano */
		Vector3 GetShakeOffsetRotation() { return baseRotate_ + offset_; }
		//void ImGuiView(const char* name);

	};
	static shake shake_;

	float shTime = 1.0f;
	float shAmp = 0.3f;
	float shFreq = 2.0f;

};