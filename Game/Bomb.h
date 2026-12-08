#pragma once
#include "Model.h"
#include "WorldTransform.h"
#include "Camera.h"
#include "AABB.h"

#include "UIElement.h"

#include "Vector.h"

/*
	プレイヤーが投げるやつ
*/
class Bomb
{
public:

    // 爆破で敵当たった判定になる半径
    static const float kBombRadius;

    /// <summary>
    /// 初期化
    /// </summary>
    /// <param name="model">爆弾モデル</param>
    /// <param name="throwPosition">投げられた位置</param>
    /// <param name="throwVelocity">投げられた初速</param>
    /// <param name="throwGravity">投げられた重力</param>
    void Initialize(Model* model, Vector3 throwPosition,Vector3 throwVelocity, Vector3 throwGravity);
    void Update();
    void Draw(Camera& camera);

    // 爆破
    void ProcessBomb();

    // ないす!のやつポップ
    void PopNiceSpeech();
    static Vector2 kSpeechOffsetPosition_;// 位置調整

    void ImGuiView();


    const Vector3& GetWorldPosition() const { return worldTransform_.translation_; }

    // 判定用
    const AABB& GetAABB() const{ return aabb_; }

    bool& IsDelete() { return isDelete_; }

private:
    
    Model* model_ = nullptr;
    WorldTransform worldTransform_;

    // 「ないす」エフェクト
    UIElement* niceUIElement_ = nullptr;

    AABB aabb_;

    Vector3 throwStartPos_;
    Vector3 throwVelocity_;
    Vector3 throwGravity_;

    bool isDelete_ = false;

    float elapsedTime_ = 0.0f;
};


