#pragma once
#include "Model.h"
#include "WorldTransform.h"
#include "AABB.h"

#include "Vector.h"

/*
	球
*/
class Bullet
{
public:

	// 誰がうったかのタイプ
	enum class OwnerType {
		kPlayer,
		kEnemy
	};


	/// <summary>
	/// 球の初期化
	/// </summary>
	/// <param name="model">弾 モデル</param>
	/// <param name="position_">放出する位置</param>
	/// <param name="velocity">角度、運動量</param>
	void Initialize(Model* model, OwnerType ownerType,Vector3 position_,Vector3 velocity);
	void Update();
	void Draw(Camera& camera);

	/*
		キャラクターと接触した際の処理
	*/
	void CollisionCharactor();

	// 判定用AABB
	const AABB& GetAABB() { return aabb_; }

	// 削除フラグ
	const bool& IsDelete() { return isDelete_; }

	//
	const OwnerType& GetOwerType() { return ownerType_; }


	//
	static void SetPause(bool b) {
		isPause_ = b;
	}
	static const bool& GetPause() { return isPause_; }


private:

	OwnerType ownerType_;// 誰がうったか


	WorldTransform worldTransform;// WorldTransform情報
	Vector3 velocity_;

	// モデル、元のモデルからクローンして使う。
	// もし弾の種類ふやしたいならBulletManagerとかでモデル読み込んだりしてタイプとかで参照したらいいとおもう
	Model* model_ = nullptr;

	AABB aabb_;// AABB情報

	bool isDelete_;

	/*
		一時停止中か
	*/
	static bool isPause_;
	
	float timer_ = 0.0f;
};

