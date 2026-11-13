#pragma once

#include "GameObject.h"
#include "FieldObject.h"

#include "Collision.h"


class Enemy : public FieldObject
{
public:

    // FieldObjectの引数をリレーする
    Enemy(Model* model, Camera* camera, const GameObjectData& data_, nlohmann::json* json)
        : FieldObject(model, camera, data_, json)
    {
        // タイプを設定
        type_ = static_cast<Type>(data_.objectID);
        subType_ = data_.subObjectID;

        // JSONのアドレスを取得
        json_ = json;
    }

    virtual ~Enemy() = default;

    virtual void Initialize() = 0;
    virtual void Update() = 0;
    virtual void Draw() = 0;


    // ***
    void onCollision(FieldObject* other, CollisionResult result) override {

        // 敵に当たったよと言う
        other->onCollisionToEnemy(this, result);

    }

    /*
        弾と当たった時の挙動(共通)
    */
    void CollisionBullet() override;


    /*
           重力
    */
    void EnemyUpdate();


    virtual void ImGuiView() = 0;

    /* 敵種類 */
    enum class EnemyType {

        kRedEnemy,

        count
    };

    /* ギミック種類名を取得 */
    static const char* GetEnemyTypeName(EnemyType type) {
        return EnemyTypeName[(int)type];
    }

protected:

    // 体力
    int hpMax;
    int hp;

private:

    // 敵の種類名
    static const char* EnemyTypeName[(int)EnemyType::count];


    // 重力加速度(下方向)
    static inline float kGravityAcceleration = 0.014f;

    // ジャンプ初速(上方向)
    static inline float kJumpAcceleration = 0.3f;


    float emitDistance = 0.05f; // 間隔？
    float emitElapsedTimer = 0.0f;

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
    void Draw();


    // プレイヤーに当たった時
    //void onCollisionToPlayer(Player* player, CollisionResult result);


    void ImGuiView() { FieldObject::ImGuiView(); };

private:

};
