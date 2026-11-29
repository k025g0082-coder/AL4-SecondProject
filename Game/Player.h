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


    // 銃モデルセット
    void SetGunModel(Model* model) { gunModel_ = model; }

    /*
       フェーズ
    */
    enum class Phase {
        kStill,     // 棒立ち
        kRun,       // 走る
        kAim,       // 構え
    };

    Phase phase_ = Phase::kStill;

    /*
        アニメ
    */
    enum class AnimePhase {
        kRun,       // 走る
        kAim,       // 構え
        kStill,     // 棒立ち
    };

    AnimePhase animePhase_ = AnimePhase::kAim;


    const float& GetWalkTimer() const { return walkTimer_; }

private:

    Model* gunModel_ = nullptr;
    WorldTransform gunWorld_;

    Vector3 gunPositionOffset_;


    // 重力加速度(下方向)
    static inline float kGravityAcceleration = 0.014f;

    // ジャンプ初速(上方向)
    static inline float kJumpAcceleration = 0.3f;


    void Bullet();

    // 弾発射時のスピード
    float kBulletSpeed = 1.0f;

    // 連射時の
    float bulletDistance = 1.0f; // 間隔
    float bulletElapsedTimer = 0.0f;


    void MoveVfxEmit();

    float emitDistance = 0.05f; // 間隔？
    float emitElapsedTimer = 0.0f;

    /* 右スティック */
    Vector2 rightStickVelocity;

    /* 左スティック */
    Vector2 leftStickVelocity;

    //
    float walkTimer_ = 0.0f;



    // 動いた時の煙
    ParticleParam moveEmitParam;

    // ジャンプ時
    ParticleParam jumpEmitParam;

    // 取得時
    ParticleParam getEmitParam;
};

