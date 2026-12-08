#pragma once
#include "Sprite.h"
#include "Text.h"

#include "UIElementAnimation.h"

#include <memory>
#include <string>
#include <vector>


enum class UIType {
    kTexture,
    kText,
};

/*
    基底
*/
class UIElement {
public:
    UIElement() {};
    ~UIElement() {};

    virtual void Initialize() = 0;
    virtual void Update() = 0;
    virtual void Draw() = 0;

    /// <summary>
    /// リセットされた場合の処理
    /// </summary>
    virtual void Reset() = 0;


    // エレメントの横幅
    virtual float GetWidth() = 0;

    // エレメントの縦幅
    virtual float GetHeight() = 0;


    // エレメントの場所
    virtual Vector2 GetCenterPosition() = 0;

    // ドラッグ時のマウスの移動の加算
    virtual void SetElapsedDragVelocity(const Vector2& v) = 0;


    // スクリーンのトランスフォーム
    virtual ScreenTransform& GetScreenTransform() = 0;

    // エレメントの大きさ
    virtual Vector2 GetScale() = 0;


    // 選択時のIMGUI画面
    virtual void ImGuiView() = 0;




    UIType type_ = UIType::kTexture;  //	タイプ

    std::string pathID_;			   //   アセット参照用

    std::string name_;                 //   エレメントの名前。
    std::string originalElementName_;  //   エレメントのオリジナルの名前。（上のは同名のelementが生成された場合に、element＿１とかで回避するため）

    std::string groupName_ = "Main";   //   グループの名前。


    /*
        アニメーション
    */

    /// <summary>
    /// 指定アニメーションを再生
    /// </summary>
    /// <param name="animeTag">アニメ名</param>
    /// <param name="isWithAllChildrens">全ての子も同じアニメ名で再生させるか</param>
    void PlayAnimation(std::string animeTag, bool isWithAllChildrens = false);

    /// <summary>
   /// アニメーションをリセットし最初の位置に戻る
   /// </summary>
   /// <param name="animeTag">アニメ名</param>
    void ResetAnimation();

    /// <summary>
    /// 指定アニメーションのループ設定
    /// </summary>
    /// <param name="animeTag">アニメ名</param>
    /// <param name="b">ループふらぐ</param>
    void SetLoop(std::string animeTag, bool b);

   // 再生してるか
    bool IsPlayingAnimation(std::string animeTag);


    UIElementAnimationDatas animationDatas_; // アニメーションのデータ

    // 再生中のアニメーションのアドレスを取得
    UIElementAnimation* GetCurrentAnimation();


    // SRT。
    Vector3 position_;
    Vector3 scale_;
    Vector3 rotation_;

    // ロードした初期のSRT。リセット時はこちらのSRTに戻す
    Vector3 firstPosition_;
    Vector3 firstScale_;
    Vector3 firstRotation_;

    /// <summary>
    /// 目的のエレメント名から、ルートから子を再帰的に検索してそのアドレスを返す
    /// </summary>
    /// <param name="childElementName"></param>
    /// <returns></returns>
    UIElement* FindChild(std::string childElementName);


   // 削除フラグ
   bool isDelete_ = false;

    /// <summary>
    /// AddUIElementで作られた物などを消す。nullptrの使えないアドレスとなるので注意
    /// </summary>
    void Delete() {
        isDelete_ = true;
    }
 
    /// <summary>
    /// prefab生成時のチラつき対策,座標セット。子も再帰的にScreenTransformに更新をかける。
    /// </summary>
    /// <param name="position"></param>
    void SetPosition(Vector2 position);


    /*
        新しい親を設定
    */
    void SetParent(UIElement* NewParent);

    // 親のアドレス
    UIElement* parent_ = nullptr;

    // 子のアドレス帳
    std::vector<UIElement*> childrens_;
    const std::vector<UIElement*>& GetChidrens()const { return childrens_; }

    // 親の名前(データ輸送用,実際の表示には使わない)
    std::string parentName_;

    
    // もしシーン側で作られたなら
    bool isCreateSceneUIElement_ = false;


    // どうしてもキャストさせる必要があったためここに定義しておき実装は派生で描くとする
    virtual void SetText(std::string t) { t; }
    virtual void SetTexture(std::string pathId) { pathId; }


    // 保存
    virtual void Serialize(nlohmann::json& j) const = 0;

    // 読み込み
    virtual void Deserialize(const nlohmann::json& j) = 0;

};

// テキスチャー
class UIElementTexture : public UIElement {
public:

    void Initialize() override;
    void Update() override;
    void Draw()   override;

    void Reset() override;

    float GetWidth() override {
        return static_cast<float>(sprite_.GetImageWidth());
    }
    float GetHeight() override {
        return static_cast<float>(sprite_.GetImageHeight());
    }

    Vector2 GetCenterPosition() override {
        return Vector2{ 
            sprite_.GetScreenTransform().matWorld_.m[3][0],
            sprite_.GetScreenTransform().matWorld_.m[3][1]
        };
    }

    void SetElapsedDragVelocity(const Vector2& v) override {
        sprite_.GetScreenTransform().translation_.x += v.x;
        sprite_.GetScreenTransform().translation_.y += v.y;
    };
    

    Vector2 GetScale() override {
        return Vector2{
            sprite_.GetScreenTransform().scale_.x,
            sprite_.GetScreenTransform().scale_.y 
        };
    }

    ScreenTransform& GetScreenTransform()override {
        return sprite_.GetScreenTransform();
    }

    /// <summary>
   /// テクスチャ変更
   /// </summary>
   /// <param name="t">文字列</param>
    void SetTexture(std::string pathId) override;


    // 選択時のIMGUI画面
    void ImGuiView() override;


    // 保存
    void Serialize(nlohmann::json& j) const override;

    // 読み込み
    void Deserialize(const nlohmann::json& j) override;

private:
    Sprite sprite_;
};

// もじ
class UIElementText : public UIElement {
public:
    void Initialize() override;
    void Update() override;
    void Draw()   override;

    void Reset() override;

    float GetWidth() override {
        return static_cast<float>(text_.GetTextWidth(text));
    }
    float GetHeight() override {
        return static_cast<float>(text_.GetTextHeight(text));
    }

    Vector2 GetCenterPosition() override {

        return Vector2{
            text_.GetScreenTransform().matWorld_.m[3][0],
            text_.GetScreenTransform().matWorld_.m[3][1],
        };

    }
    void SetElapsedDragVelocity(const Vector2& v) override {
        text_.GetScreenTransform().translation_.x += v.x;
        text_.GetScreenTransform().translation_.y += v.y;
    };

    Vector2 GetScale() override {
        return {1.0f,1.0f};
    }


    ScreenTransform& GetScreenTransform() override {
        return text_.GetScreenTransform();
    }

    // 選択時のIMGUI画面
    void ImGuiView()override;

    /// <summary>
    /// 表示させる文字セット
    /// </summary>
    /// <param name="t">文字列</param>
    void SetText(std::string t) override {
        text = t;
    }

    // 保存
    void Serialize(nlohmann::json& j) const override;

    // 読み込み
    void Deserialize(const nlohmann::json& j) override;

private:

    Text text_;
    fontLayout layout;

    std::string text;


};

/* 一つのキャンバス内全てのUIデータ */
struct UIData {

    // 名前　キャンバスレイヤーの名前からもらう（予定）
    std::string name_;

    // 表示非表示
    bool isView_ = true;

    // UIElementたち
    std::vector<std::unique_ptr<UIElement>> elements_;

};
