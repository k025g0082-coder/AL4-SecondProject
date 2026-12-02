#pragma once
#include "Scene.h"

#include "Sprite.h"
#include "Model.h"
#include "Text.h"
#include "Camera.h"

#include "Input.h"

#include "UIElement.h"

#include <string>
#include <nlohmann/json.hpp>

// ステージ一つ分の情報
struct StageSection {

	void Initialize();
	void RenameStage(std::string stageName);

	bool isInited_ = false;

	UIElement* stageUIElement_ = nullptr;			  // UIElementのPrefabのアドレス
	std::string stageName_ = "stage";				  // ステージ名
	std::string jsonPath_ = "";						  // ステージのjsonPath
	float clearTime_ = 0.0f;						  // 最短クリアタイム
	int evaluation_ = 0;							  // 星３段階ちゅうの評価

	Vector3 stageSeqtionPos_ = { 0.0f, 0.0f, 0.0f };  // ステージセクションの座標

	WorldTransform groundWorld_;					  // 地面のワールド座標

};

class FieldSelectScene :
	public Scene
{
public:
	FieldSelectScene() : Scene("FieldSelectScene") {}

	void Init() override;
	void Update(Input* input) override;
	void Draw() override;

	

	int timer = 0;

	bool visible = false;

private:

	void Reset();

	// セーブデータ保存先
	const std::string kSaveDataJsonPath_ = "resources/saveData.json";

	Camera camera;

	Sprite sprite;
	Model* model = nullptr;
	Model* modelField = nullptr;

	Model* playerModel_ = nullptr;

	// セーブデータの読み書き
	void LoadStageData();
	void SaveStageData();


	// ステージセクションの初期化
	void StageSectionsInitialize();

	// ステージセクションの位置情報の更新
	void UpdateStageSectionPosition();

	// セクション同士の幅
	float spancing = 13.0f;
	float spancingUIElement = 5.0f;

	Vector2 kStageSectionOriginOffset_ = { 0.0f,0.0f };	     		// UISectionの開始位置オフセット

	Vector3 kStageSectionUIElementOffset_ = { 0.0f, 1.0f, 0.0f };							// UIElementPrefabの位置オフセット
	Vector3 kStageSectionGroundOffset_ = { 0.0f,-5.0f,0.0f };		// 下の地面の位置オフセット


	// Targetカメラ地点
	float targetCameraPositionX_ = 0.0f;
	float kTargetCameraFollowSpeed_ = 0.01f;


	// プレイヤー歩く初期化
	void PlayerWalkInit(int direction);

	bool isPlayerWalk_ = false;
	float playerWalkTimer_ = 0.0f;
	const float kPlayerWalkTime_ = 0.4f;

	Vector3 prevPlayerPosition_;
	Vector3 targetPlayerPosition_;

	float timer_ = 0.0f;


	// ステージ名にちなんでJsonPathを設定
	void SetJsonPath(StageSection& stage);

	std::vector<StageSection> stageList_;

	int currentStageIndex_ = 0;
	int prevStageIndex_ = 0;

	Text text;
	Text eventText;

};

// 保存 / 読み込み
void to_json(nlohmann::json& j, const StageSection& v);
void from_json(const nlohmann::json& j, StageSection& v);