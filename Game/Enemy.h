#pragma once

#include "GameObject.h"
#include "FieldObject.h"

#include "Collision.h"


#include "Player.h"

#include <vector>
#include <memory>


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


    // 移動、重力などメインとなる処理
    void EnemyUpdate();


    /*
        ステアリング行動を用いた移動処理
    */
    void EnemyUpdateMode();

    // フィールド上全ての壁とのRay判定
    bool CheckRayHitAnyWall( const Ray& ray,float maxDist );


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

    /*
        索敵(プレイヤー)用　範囲
    */
    static float kSearchPlayerRange;

    // 見つけた際の処理
    void FindPlayer();


    const bool& IsFindPlayer() const { return isFindPlayer_; }


    // プレイヤーアドレスをセット
    static void SetPlayer(Player* player) {
        player_ = player;
    }
    // 障害物のリストをセット
    static void SetWalls(std::vector<std::unique_ptr<FieldObject>>* walls) {
        walls_ = walls;
    }


    // プレイヤーのアドレス
    static Player* player_;

    // 壁リストのアドレス
    static std::vector<std::unique_ptr<FieldObject>>* walls_;

protected:

    // 発見時プレイヤーに近寄るか
    bool isFindApporoach_ = true;

    // 近寄る速度
    float speed = 0.02f;

    // 体力
    int hpMax;
    int hp;


    // プレイヤーを見つけた
    bool isFindPlayer_ = false;
private:

    // 敵の種類名
    static const char* EnemyTypeName[(int)EnemyType::count];


    // 重力加速度(下方向)
    static inline float kGravityAcceleration = 0.014f;

    // ジャンプ初速(上方向)
    static inline float kJumpAcceleration = 0.3f;


    float emitDistance = 0.05f; // 間隔？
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
    void Draw();


    // プレイヤーに当たった時
    //void onCollisionToPlayer(Player* player, CollisionResult result);


    void ImGuiView() { FieldObject::ImGuiView(); };

private:

};
