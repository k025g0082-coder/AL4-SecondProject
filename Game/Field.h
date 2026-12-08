#pragma once

/*　20261031

    フィールドのお試し

    1) エディタ側から、各オブジェクトのJSONを受け取る。
        位置情報なども入れる

    2) 位置情報など基本情報から、ギミッククラスで配置
        各ギミックの値の調整はIMGUIを参照できるようにする

   ..という一連のデモ

*/

#include "Scene.h"
#include "Camera.h"
#include "Model.h"

#include <string>

#include <memory>

#include "FieldObject.h"
#include "FieldGimmick.h"
#include "FieldItem.h"

#include "Bullet.h"
#include "Bomb.h"

#include "Player.h"
#include "Enemy.h"

#include "HierarchyNode.h"

#include <vector>
#include <algorithm>
#include <unordered_map>
#include "Vector.h"

#include "UIElement.h"

class Field :
    public Scene
{
public:

    Field() : Scene("Field") {}

    void Init();
    void Update(Input* input);
    void Draw(Camera& camera);

    void FieldLoad();

    void FieldLayerLoad(std::string layerName);

    /*
        各フェーズ
    */
    enum class Phase {
        kNone,
        kStart,     // 開始
        kGame,      // プレイ中
        kClear,     // クリア
        kGameover   // ゲームオーバー
    };


    /* 　オブジェクトの生成　 */
    void CreateGameObject(const uint32_t& type, const uint32_t& subType, ModelNode& hierarchy);


    /* エディタで生成などされた際のラムダ式関数の登録 */
    void CreateFunctionRegion();
    void DeleteFunctionRegion();


    /// <summary>
    /// 弾登録
    /// </summary>
    /// <param name="type">誰が撃ったかというタイプ</param>
    /// <param name="position">座標</param>
    /// <param name="velocity">運動量</param>
    static void AddBullet(Bullet::OwnerType type, Vector3 position, Vector3 velocity);

   /// <summary>
   /// 爆弾登録
   /// </summary>
   /// <param name="position">座標</param>
   /// <param name="velocity">初速</param>
   /// <param name="gravity">重力</param>
    static void AddBomb (Vector3 position, Vector3 velocity, Vector3 gravity);


    // 対応したFieldObjectをゲット
    static FieldObject* GetUniqueIdToFieldObject(uint32_t uniqueId) {

        auto it = uniqueIdMap_.find(uniqueId);
        if (it != uniqueIdMap_.end()) {
            return it->second; // 見つかった場合は生ポインタを返す(.get())
        }
        return nullptr; // 見つからなかった場合は nullptr
    }

private:

    std::string stageName_;// ステージ名

    Phase phase_;
    Phase phaseRequest_ = Phase::kStart;// 最初はStartフェーズから

    bool isTutorialMode_ = false;

    void Reset();

    // 一時停止
    void SetPause(bool b);

    // チュートリアルの各フェーズ
    enum class TutorialPhase {
        kWalk,
        kJump,
        kCameraMove,
        kAttack,
    };
    // 現在のフェーズ番号
    int tutorialPhaseIndex_ = 0;

    void TutorialUpdate();//



    // 各フェーズ初期化
    void ChangePhaseInitialize();

    // フェーズ切り替え
    void ChangePhaseRequest(Phase phase);

    // 各フェーズの更新
    void PhaseStartUpdate();
    void PhaseGameUpdate();
    void PhaseClearUpdate();
    void PhaseGameoverUpdate();


    // クリア時のカメラの画角. プレイヤーを０，０としてみた時の座標
    Vector3 clearTargetCameraPosition_ = Vector3{ 0.4f,1.119f,-5.515f };
    Vector3 clearTargetCameraRotation_ = Vector3{ 0.196f,0.211f,0.000f };


    /* 
        全フェーズ共通タイマー
    */
    float phaseTimer_ = 0; 


    //float phaseSectionTimer_ = 0;

    // フェーズ内セクションの共通ステップ。進行度の管理とかにつかう
    int   phaseSectionStep_ = 0;    


    float kLimitFallY = -30.0f;


    //
    UIElement* startUIElement_ = nullptr;

    UIElement* resultReturnUIElement_ = nullptr;

    UIElement* clearLogoUIElement_ = nullptr;
    UIElement* clearStarUIElement_ = nullptr;
    UIElement* gameOverLogoUIElement_ = nullptr;



    Camera camera_;

    Model* playerModel_ = nullptr;
    Model* gunModel_ = nullptr;
    Model* itemModel_ = nullptr;
    Model* blockModel_ = nullptr;

 

    static Model* bulletModel_;
    static Model* bombModel_;

    // debagguyou jikan heranai
    bool isStopRemindTime_ = false;

    // プレイヤー
    std::unique_ptr <Player> player_;


    // 生成時、ユニークＩＤを記録
    void RecordUniqueId(FieldObject* object);

    // フィールドのUniqueIDとそのインスタンスの対応表
    static std::unordered_map<uint32_t, FieldObject*> uniqueIdMap_;

    
    // 敵リスト
    std::vector<std::unique_ptr<Enemy>> enemys_;
    int enemyCount_ = 0;
    int preEnemyCount_ = 0;


    // プレイヤーとの索敵処理
    void SearchPlayer(Enemy* enemy);


    // ブロック等のリスト
    std::vector<std::unique_ptr<FieldObject>> blocks_;

    // ギミックのリスト
    std::vector<std::unique_ptr<FieldGimmick>> gimmicks_;

    // アイテムのリスト
    std::vector<std::unique_ptr<FieldItem>> items_;


    // 制限時間(秒
    float remainingSecondTime_;
    float remainingSecondTimeMax_ = 10.0f;

    /*
        画面上のUI
    */
    Sprite UIEnemyViewBack_;
    Text UIRemainingTimeText_;
    Vector2 UIRemainingTimeTextPosition_;

    std::vector<std::unique_ptr<Sprite>> UIEnemyIcons_;

    Vector2 UIEnemyViewBackOffsetPosition_ = {18.0f,18.0f};
    Vector2 UIEnemyIconOffsetPosition_ = { 180.0f,-12.0f };

    float UIEnemyIconMargin_ = 72.0f;

    // フィールド内の★３評価の最短タイム
    float fieldClearMinTime_ = 0.0f;

    // 最後の星評価
	int starEvaluation_ = 0;
    void SetStarEvaluation();

    // 弾リスト
    static std::vector<Bullet> bullets_;

    // 爆弾リスト
    static std::vector<Bomb> bombs_;


    // 爆弾を全ての敵、地面と判定
    void ToBombCollisionAllCharactor(Bomb& bomb);

    // 弾をプレイヤー、全ての敵と判定
    void ToBulletCollisionAllCharactor(Bullet& bullet);


    // リスト削除用           
    template<typename T>
    bool DeleteObject(
        std::vector<std::unique_ptr<T>>& objects,
        const ModelNode& hierarchy) {

        auto it = std::find_if(
            objects.begin(),
            objects.end(),
            [&hierarchy](const std::unique_ptr<T>& obj) {
                return obj->GetHierarchy() == &hierarchy;
            }
        );

        if (it == objects.end()) {
            return false;
        }

        
        /* 記録用マップからも削除 */
        FieldObject* fieldObject = it->get();

        auto itt = uniqueIdMap_.find(fieldObject->GetUniqueID());
        if (itt != uniqueIdMap_.end())// 存在すれば？
            uniqueIdMap_.erase(itt);


        objects.erase(it);
        
        return true;
    }
};

