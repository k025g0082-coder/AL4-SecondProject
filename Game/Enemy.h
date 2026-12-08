#pragma once

#include "GameObject.h"
#include "FieldObject.h"

#include "Collision.h"


#include "Sprite.h"

#include "Player.h"

#include <vector>
#include <memory>


class Enemy : public FieldObject
{
public:

    // FieldObjectの引数をリレーする
    Enemy(Model* model, Model* gunModel, const GameObjectData& data_, nlohmann::json* json)
        : FieldObject(model, data_, json)
    {
        //
        gunModel_ = gunModel;

        // タイプを設定
        type_ = static_cast<Type>(data_.objectID);
        subType_ = data_.subObjectID;

        // JSONのアドレスを取得
        json_ = json;


        // リスポーンタイプ取得
		if (json_ && (*json_).contains("respownType"))
		    respownType_ = static_cast<RespownType>((*json_)["respownType"].get<int>());


    }

    virtual ~Enemy() = default;

    virtual void Initialize() = 0;
    virtual void Update() = 0;
    virtual void Draw(Camera& camera) = 0;

    /* 
        敵フェーズ
    */
    enum class Phase {

        kNone,

        kFind,      // 索敵
        kFinded,    // 発見後
        kDeath,      // 死

    };

    // 各フェーズ初期化
    void ChangePhaseInitialize();

    // フェーズ切り替え
    void ChangePhaseRequest(Phase phase);


    // ***
    void onCollision(FieldObject* other, CollisionResult result) override {

        // 敵に当たったよと言う
        other->onCollisionToEnemy(this, result);

    }

    /*
        弾と当たった時の挙動(共通)
    */
    void CollisionBullet() override;


    // 移動、重力などメインとなる処理
    void BasePhaseUpdate();

    /// <summary>
    /// プレイヤーに向けて定期的に弾発射
    /// </summary>
    /// <param name="bulletDistance">連射の間隔</param>
    /// <param name="ulletSpeed">珠速さ</param>
    void BulletToPlayer(float bulletDistance ,float bulletSpeed = 0.4f);


    /*
        ステアリング行動を用いた移動処理
    */
    void EnemyUpdateMode();

    // フィールド上全ての壁とのRay判定
    bool CheckRayHitAnyWall( const Ray& ray,float maxDist );


    virtual void ImGuiView() = 0;


    static void BaseImGuiView();


    // ダメージ
    void Damage(int hitPoint) {

        hp -= hitPoint;

        if (hp <= 0 && phase_ != Phase::kDeath) {
            //
            ChangePhaseRequest(Phase::kDeath);
        }
    }

    /*
        索敵(プレイヤー)用　範囲
    */
    static float kSearchPlayerRange;


    // 見つけた際の処理
    void FindPlayer();


    const Phase& GetPhase() const { return phase_; }


    // プレイヤーアドレスをセット
    static void SetPlayer(Player* player) {
        player_ = player;
    }
    // 障害物のリストをセット
    static void SetWalls(std::vector<std::unique_ptr<FieldObject>>* walls) {
        walls_ = walls;
    }

  

    /* 敵種類 */
    enum class EnemyType {

        kRedEnemy,

        count
    };
    const EnemyType& GetType() const{ return enemyType_; }

    /* 敵の種類名を取得 */
    static const char* GetEnemyTypeName(EnemyType type) {
        return EnemyTypeName[(int)type];
    }

    // プレイヤーのアドレス
    static Player* player_;

    // 壁リストのアドレス
    static std::vector<std::unique_ptr<FieldObject>>* walls_;

    /*
        アニメ
    */
    enum class AnimePhase {

        kNone,       //
        kDeath,      // 死
        kStill,     // 棒立ち
        kRun,       // 走る
    };


    // 敵共通のオフセット
    static Vector3 kEnemyGunPositionOffset_;

    // 体力バー位置のオフセット
    static Vector2 kEnemyHpBarPositionOffset_;

    /*
        リスポーンタイプ
    */
    enum class RespownType {

        kInitialize,  // 初期化時にリスポーン
        kComeNear,    // プレイヤーに一定近づいたらリスポーン

        count
    };

    // リスポーン（描画・重力など開始）
    void Respown() {
		isRespowned_ = true;
    }

    const RespownType& GetRespownType() const { return respownType_; }

protected:

    EnemyType   enemyType_;
    RespownType respownType_ = RespownType::kInitialize;

    Phase phase_;
    Phase phaseRequest_ = Phase::kFind;

    AnimePhase animePhase_ = AnimePhase::kStill;

    bool isRespowned_ = false;

    /*
        全フェーズ共通タイマー
    */
    float phaseTimer_ = 0;


    // 発見時プレイヤーに近寄るか
    bool isFindApporoach_ = true;

    // 近寄る速度
    float speed = 0.04f;

    // 体力
    int hpMax;
    int hp;


    // 銃モデル
    Model* gunModel_ = nullptr;
    WorldTransform gunWorld_;

    // 体力バー
    Sprite hpBarFront_;
    Sprite hpBarBack_;


    // 弾発射時の間隔タイマー
    float bulletElapsedTimer = 0.0f;

private:
    void Bullet(float bulletSpeed);


    // 敵の種類名
    static const char* EnemyTypeName[(int)EnemyType::count];


    // 重力加速度(下方向)
    static inline float kGravityAcceleration = 0.014f;

    // ジャンプ初速(上方向)
    static inline float kJumpAcceleration = 0.3f;


    float emitDistance = 0.08f; // 間隔？
    float emitElapsedTimer = 0.0f;


    /// <summary>
    /// 方向ベクトルの回転
    /// </summary>
    /// <param name="v">方向ベクトル</param>
    /// <param name="rad">角度</param>
    /// <returns></returns>
    Vector3 RotateY(const Vector3& v, float rad);



    // 動いた時の煙
    //ParticleParam moveEmitParam;

    //// ジャンプ時
    //ParticleParam jumpEmitParam;

    //// 取得時
    //ParticleParam getEmitParam;
};


/// <summary>
/// 赤い敵
/// </summary>
class RedEnemy : public Enemy {
public:

    // ★ DemoGimmick のコンストラクタをそのまま引き継ぐ
    using Enemy::Enemy;

    /* 基底クラスと同じ処理をしたい場合・・書かなくてよい */
    void Initialize();
    void Update();
    void Draw(Camera& camera);


    // プレイヤーに当たった時
    //void onCollisionToPlayer(Player* player, CollisionResult result);


    void ImGuiView() { Enemy::ImGuiView(); };

private:

 

};
