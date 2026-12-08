#pragma once

#include "GameObject.h"
#include "FieldObject.h"
#include "FieldItem.h"

#include "HierarchyPanel.h"

#include "Collision.h"
#include "Input.h"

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

    // ボム獲得
    bool AddBombCount() { 

        if (bombCount_ < kBombCountMax) {
            bombCount_++;
            return true;
        }

        return false;
    }
    
    // ボムを取ったか（イベ用
    static bool isBombGet_;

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
        爆弾
    */
    int bombCount_ = 0;
    const int kBombCountMax = 3;// 最大３つ

    Sprite bombSprite_;
    std::vector<ScreenTransform> bombScreenTransforms_;

    Vector3 kBombIconBeginPosition_{ 60.0f, 570.0f };
    float kBombIconMargin_ = 70.0f;

    /*
        投げる - 曲線描画の設定’ｓ
    */
    Model* throwSphereModel_ = nullptr;

    static constexpr int kMaxCurveSteps = 60;           // 曲線の最大ステップ数
    static constexpr int kCurveDrawStep = 3;            // 投げるときの表示いくつにするか
    std::vector < WorldTransform > throwSphereWorld_;  // いちいちワールド座標　めんどくせええ


    float throwDirection_ = 0.0f;                    // 投げる向き。0基準

    float throwBasePower = 8.0f;                         // 投げる強さのベース。スティック触っていない場合はこれ
    float throwBaseUpwardForce = 8.0f;                   // 上向きに放り投げる力のベース。スティック触っていない場合はこれ

    Vector3 throwOffsetPosition_ = { 0, 1.0f, 0 };   // 曲線開始のオフセット座標
    Vector3 throwGravity_ = { 0,-20.0f,0 };          // 曲線の重力

    // follow用
    Vector3 targetDirection_;
    Vector3 currentThrowVelocity_;

    std::vector<Vector3> throwPoints_;   // 曲線の点


    /// <summary>
    /// 投げる方向を返す
    /// </summary>
    /// <param name="velocity">キーやスティックなどの、０．０ｆ～１．０ｆ</param>
    /// <returns></returns>
    Vector3 GetThrowDirection(Vector2 velocity);

    // スティック
    Vector2 GetStickVelocity() { 
        return Input::GetInstance()->GetRightStick();
    }

    // キー
    Vector2 GetKeyVelocity();
    bool isThrowing_ = false;

 
   // カーブポイントのリストゲット
    std::vector<Vector3> GetCurvePoints(
        const Vector3& startPos,
        const Vector3& velocity,
        const Vector3& gravity = Vector3(0.0f, -20.0f, 0.0f),
        float groundY = 0.0f,
        float timeStep = 0.05f,
        int maxSteps = 60
    );

    // カーブ描画
    void DrawCurve(const std::vector<Vector3>& points);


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

    float emitDistance = 0.065f; // 間隔？
    float emitElapsedTimer = 0.0f;

    /* 右スティック */
    Vector2 rightStickVelocity;

    /* 左スティック */
    Vector2 leftStickVelocity;

    //
    float walkTimer_ = 0.0f;

    // 前回動いたかの保存
    bool isPrevMoving = false;
    
    //
    float bombCursorElapsedTimer_ = 0.0f;


    // 動いた時の煙
    ParticleParam moveEmitParam;

    // ジャンプ時
    ParticleParam jumpEmitParam;

    // 取得時
    ParticleParam getEmitParam;
};

