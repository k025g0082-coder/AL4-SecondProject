#pragma once

#include "GameObject.h"
#include "FieldObject.h"
#include "FieldItem.h"

#include "HierarchyPanel.h"

#include "Collision.h"

#include "Particle.h"

#include <vector>

class Player : public FieldObject
{
public:

    // ★ コンストラクタをそのまま引き継ぐ
    using FieldObject::FieldObject;

    void Initialize() override;
    void Update() override;
    void Draw() override;

    // ***
    void onCollision(FieldObject* other, CollisionResult result) override {

        // プレイヤーに当たったよと言う
        other->onCollisionToPlayer(this,result);

    }

    void onCollisionToGimmick(FieldGimmick* gimmick, CollisionResult result) override;
    void onCollisionToItem(FieldItem* gimmick, CollisionResult result) override;


    /*
      弾と当たった時の挙動
    */
    void CollisionBullet() override;



    void ImGuiView() override;

private:

    // 重力加速度(下方向)
    static inline float kGravityAcceleration = 0.014f;

    // ジャンプ初速(上方向)
    static inline float kJumpAcceleration = 0.3f;


    float emitDistance = 0.05f; // 間隔？
    float emitElapsedTimer = 0.0f;

    /* 右スティック */
    Vector2 rightStickVelocity;

    /* 左スティック */
    Vector2 leftStickVelocity;


    // 動いた時の煙
    ParticleParam moveEmitParam;

    // ジャンプ時
    ParticleParam jumpEmitParam;

    // 取得時
    ParticleParam getEmitParam;
};

