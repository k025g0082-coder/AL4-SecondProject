#pragma once

#include "GameObject.h"
#include "FieldObject.h"
#include "FieldItem.h"

#include "HierarchyPanel.h"

#include "Collision.h"

#include "Sprite.h"
#include "Particle.h"

#include <vector>

class Player : public FieldObject
{
public:

    // ★ コンストラクタをそのまま引き継ぐ
    using FieldObject::FieldObject;

    void Initialize() override;
    void Update() override;
    void Draw(Camera& camera) override;

    // ***
    void onCollision(FieldObject* other, CollisionResult result) override {

        // プレイヤーに当たったよと言う
        other->onCollisionToPlayer(this,result);

    }

    void onCollisionToGimmick(FieldGimmick* gimmick, CollisionResult result) override;
    void onCollisionToItem(FieldItem* gimmick, CollisionResult result) override;


    // クリアの際の初期化
    void ClearPhaseInitialize();
    bool isClear_ = false;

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
        kDeath      // 死
    };

    Phase phase_ = Phase::kStill;

    /*
        アニメ
    */
    enum class AnimePhase {
        kRun,       // 走る
        kDeath,     // 死
        kStill,     // 棒立ち
        kClear,     // クリア
    };

    AnimePhase animePhase_ = AnimePhase::kStill;


    const float& GetWalkTimer() const { return walkTimer_; }


	// 死亡（デバッグ用）
    void Dead() {
        if (phase_ != Phase::kDeath) {
            phase_ = Phase::kDeath;
            model_->ChangeAnimeIndex((int)AnimePhase::kDeath, false);
        }
    }

    // 死んでるか
    const bool& IsDeath() const {
        return phase_ == Phase::kDeath;
    }

    bool& IsMuteki() { return isMuteki_; }

    // 落ちたらリスポーン
    void FalledRespown() {
		worldTransform.translation_ = beginPosition_;
		velocity_ = { 0,0,0 };
		phase_ = Phase::kStill;
		model_->ChangeAnimeIndex((int)AnimePhase::kStill); 
    }

private:

    // 最初位置
    Vector3 beginPosition_;


    // 体力バー
    Sprite hpBarFront_;
    Sprite hpBarBack_;

    // 体力
    int hpMax;
    int hp;
    Vector2 kHpBarPositionOffset_ = { 654.0f,602.0f };

    /*
    bool isDeath_ = false;
    float deathTimer_ = 0.0f;
    */

    // ★むてき★
    bool isMuteki_ = false;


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
    float bulletDistance = 2.0f; // 間隔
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

