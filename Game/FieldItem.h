#pragma once
#include "FieldObject.h"

//== デモのアイテムの基底クラス  ==//
class FieldItem : public FieldObject {
public:

    // FieldObjectの引数をリレーする
    FieldItem(Model* model, const GameObjectData& data_, nlohmann::json* json)
        : FieldObject(model, data_, json)
    {
        // タイプを設定
        type_ = static_cast<Type>(data_.objectID);
        subType_ = data_.subObjectID;

        // JSONのアドレスを取得
        json_ = json;
    }

    virtual ~FieldItem() = default;

    virtual void Initialize() = 0;
    virtual void Update() = 0;
    virtual void Draw(Camera& camera) = 0;


    // ***
    void onCollision(FieldObject* other, CollisionResult result) override {

        // アイテムに当たったよと言う
        other->onCollisionToItem(this, result);

    }

    virtual void ImGuiView() = 0;

    /* アイテム種類 */
    enum class ItemType {

        kCoin,
        kBomb,

        count
    };

    /* ギミック種類名を取得 */
    static const char* GetItemTypeName(ItemType type) {
        return ItemTypeName[(int)type];
    }

protected:


private:

    // アイテムの種類名
    static const char* ItemTypeName[(int)ItemType::count];
};



/// <summary>
/// コイン
/// </summary>
class ItemCoin : public FieldItem {
public:

    // ★ DemoGimmick のコンストラクタをそのまま引き継ぐ
    using FieldItem::FieldItem;

    /* 基底クラスと同じ処理をしたい場合・・書かなくてよい */
    void Initialize();
    void Update();
    void Draw(Camera& camera);


    // プレイヤーに当たった時
    void onCollisionToPlayer(Player* player, CollisionResult result);


    void ImGuiView() { FieldObject::ImGuiView(); };
private:

    bool isGoal_ = false;

};



/// <summary>
/// ボム - プレイヤーと接触でボムカウント加算
/// </summary>
class ItemBomb : public FieldItem {
public:

    // ★ DemoGimmick のコンストラクタをそのまま引き継ぐ
    using FieldItem::FieldItem;

    /* 基底クラスと同じ処理をしたい場合・・書かなくてよい */
    void Initialize();
    void Update();
    void Draw(Camera& camera);


    // プレイヤーに当たった時
    void onCollisionToPlayer(Player* player, CollisionResult result);


    void ImGuiView() { FieldObject::ImGuiView(); };
private:

    bool isGoal_ = false;

};