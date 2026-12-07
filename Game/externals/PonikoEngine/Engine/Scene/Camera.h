#pragma once
#include "Matrix.h"
#include "WorldTransform.h"

#include "Coordinate.h"

#include "AABB.h"
#include "Plane.h"

#include "Ray.h"

#include "Easing.h"

#include <numbers>
#include <optional>

class Camera
{
public:
	void Initialize();
	void Update();

	// Srt
	Vector3& GetWorldPosition() {return worldTransform_.translation_;}
	Vector3& GetRotation() { return worldTransform_.rotation_; }


	WorldTransform& GetWorldTransform()
	{
		return worldTransform_;
	}

	// 読み取り専用
	const WorldTransform* GetWorldTransform() const { return &worldTransform_; }


	// 設定
	void SetWorldTransform(const WorldTransform& w)
	{
		worldTransform_ = w;
	}


	// ビュー
	Matrix4x4 GetViewMatrix() { return viewMatrix; }
	void SetViewMatrix(Matrix4x4 matWorld) { 
		viewMatrix = matWorld;
	}

	// プロジェクション
	Matrix4x4 GetProjectionMatrix() { return projectionMatrix; }

	void UpdateMatrix();


	// 他のカメラの情報をコピーする
	void SetCamera(Camera camera);


	// エディターモードかをセット
	void SetEditorMode(bool b) { isEditorMode_ = b; }

	enum class Mode {
		kNormal,		// SRTから行列を作る
		kSpherical,		// 球面座標
		kEvent			// イベントなどの更新だけする
	};

	Mode mode_ = Mode::kNormal;
	Mode prevMode_ = Mode::kNormal;

	void SetCameraMode(Mode mode) { mode_ = mode; }
	const Mode& GetCameraMode() const{ return mode_; }

	/// <summary>
	/// 今のカメラ画角から、他カメラまで補完する
	/// </summary>
	/// <param name="target">目標カメラ地点</param>
	/// <param name="duration">かける時間</param>
	/// <param name="type">補完タイプ</param>
	void SetOtherTransionCamera(Camera& target, float duration, EasingType type);
	void SetOtherTransionCamera(const Vector3& targetPos,const Vector3& targetRot , float duration, EasingType type);

	/// <summary>
	/// 転移後、元の座標まで戻す
	/// </summary>
	/// <param name="duration"></param>
	/// <param name="type"></param>
	void ReturnToGameCamera(float duration, EasingType type);

	const bool& IsOtherCameraTransitioning()const { return isOtherCameraTransitioning_; }


	/// <summary>
	/// ある原点中心にカメラ回す. camera.Updateはよばない
	/// </summary>
	/// <param name="pos">原点</param>
	/// <param name="offset">原点からの距離</param>
	/// <param name="theta">横</param>
	/// <param name="phi">縦</param>
	void SphericalCameraUpdate(Vector3 targetPos, float offset, float theta, float phi = -std::numbers::pi_v<float> / 2.0f);

	/// <summary>
	/// ある原点中心にカメラ回す. カメラ内蔵用　camera.Updateはよばない
	/// </summary>
	/// <param name="targetPos">ターゲット座標</param>
	/// <param name="Follow">Followでゆっくり補間時間</param>
	void SphericalCameraUpdate();

	void SphericalImGuiView();

	/// <summary>
	/// 球面座標ようのデータをセットする(毎回追従させるなら毎回呼ぶ)
	/// </summary>
	/// <param name="targetPosition">追従する対象の座標</param>
	/// <param name="interpolation">追従の補完の具合</param>
	void SetSphericalCamera(Vector3 targetPosition, float interpolation = 0.2f) {
		spherical_.targetPosition = targetPosition;
		spherical_.interpolation = interpolation;
	}

	Spherical& GetSpherical() { return spherical_.targetSpherical; }


	// カメラの前方向をとる（方向ベクトル）
	Vector3 GetForward() const
	{
		Matrix4x4 worldMatrix =
			MakeAffineMatrix(
				worldTransform_.scale_,
				worldTransform_.rotation_,
				worldTransform_.translation_
			);

		Vector3 forward{
			worldMatrix.m[2][0],
			worldMatrix.m[2][1],
			worldMatrix.m[2][2]
		};

		return Normalize(forward);
	}

	/*
		投影タイプ
	*/
	enum class ProjectionPlane {
		XY,// 水平
		XZ,// 地面など
		YZ // カメラに対して縦
	};

	/// <summary>
	/// ある座標をもとに前方向を作る
	/// </summary>
	/// <param name="target">ターゲットの座標</param>
	/// <param name="plane">投影タイプ</param>
	/// <returns></returns>
	Vector3 GetForward(Vector3 target, ProjectionPlane plane = ProjectionPlane::XY) const;

	/* 
		ワールド座標 → スクリーン座標
	*/
	Vector2 WorldToScreen(const Vector3& worldPosition) const;


	/*
		縦横の大きさからRayをつくる
	*/
	Ray ScreenPointToRay(Vector2 point, float width, float height);


	// デバッグ用の視錐台を描画
	void DrawViewFrustum(Vector4 color = { 1, 1, 0, 1 });

private:

	// 初期カメラ位置
	WorldTransform worldTransform_;

	// ビュー
	Matrix4x4 viewMatrix;

	// プロジェクション
	Matrix4x4 projectionMatrix;


	// エディターモードか？
	bool isEditorMode_ = false;


	/*
		球面補完の際の設定事項
	*/
	struct SphericalCamera {

		Vector3 targetPosition;
		float interpolation = 0.2f;

		// 球面座標系。補間対象のターゲット用
		Spherical targetSpherical{
			6.0f, // どれくらい原点から離れるか
			0,
			-std::numbers::pi_v<float> / 2.0f
		};
	};

	// 補間する方
	SphericalCamera spherical_;


	/*
		他のカメラに補完する際の設定事項
	*/
	struct OtherCameraTransition {

		bool isActive = false;       // 補間中フラグ

		Vector3 prevPos{};           // 開始時の位置
		Vector3 prevRot{};           // 開始時の回転
		Vector3 targetPos{};         // 目標の位置
		Vector3 targetRot{};         // 目標の回転

		float duration = 0.0f;       // かける時間
		float timer = 0.0f;          // 経過時間

		EasingType easeType = EasingType::None; // 補間方法

	};
	OtherCameraTransition otherCameraTransition_;

	// 他カメラに補間処理
	void LerpOtherCameraTransition();
	bool isOtherCameraTransitioning_ = false;
	
	// 元カメラに転移する際のフラグ
	bool isReturnToGameCameraMode_ = false;


	// 投影の設定ｓ
	float fovY_ = 45.0f * (std::numbers::pi_v<float> / 180.0f);
	float aspect_ = 16.0f / 9.0f;

	float farZ_ = 500.0f;
	float nearZ_ = 0.1f;

	/*
		SphericalをFollow補間
	*/
	void FollowSpherical();
	Vector3 ExtractRotation(const Matrix4x4& m, const Vector3& scale);


	// Follow補完時間
	float followInterpolation_ = 0.0f;
};

