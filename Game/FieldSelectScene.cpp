#include "FieldSelectScene.h"

#include "WinApp.h"

#include "Editor.h"

#include "UIManager.h"
#include "Player.h"

#include "EventPanel.h"


#include "SoundManager.h"


#include "Timer.h"

#include "SceneComponentLoader.h"
#include <misc/cpp/imgui_stdlib.h>
/*
	シーンを登録する
*/
REGISTER_SCENE(FieldSelectScene);

std::vector<StageSection> FieldSelectScene::stageList_;

// セーブデータ保存先
const std::string FieldSelectScene::kSaveDataJsonPath_ = "resources/saveData.json";


void FieldSelectScene::Init()
{
	//
	Scene::SetSceneCamera(&camera);


	// カメラ
	camera.Initialize();

	// Editor側から初期カメラ位置情報を引っ張ってくる
	if (auto it = Editor::FindCameraInHierarchy("TitleSceneCamera")) {
		camera.SetCamera(*it);
	}


	// プレイヤーモデル
	playerModel_ = Model::CreateOBJ("resources/Models/player/player.fbx");
	playerModel_->GetWorldTransform().scale_ = { 2.0f,2.0f,2.0f };

	playerModel_->GetWorldTransform().rotation_.y = -std::numbers::pi_v<float> / 2.0f;// 座標系に合わせる(前向く)
	playerModel_->ChangeAnimeIndex((int)Player::AnimePhase::kStill);

	// 音
	SoundLoad();

	//
	Reset();

	// 地面
	modelField = Model::CreateOBJ("resources/Models/kenney_mini-forest/patch-grass.obj");

	/* シーン読み込み時限定 */
	if (!isSceneInit_) {

		// 各ステージデータをロード
		LoadStageData();

		isSceneInit_ = true;
	}

	// 各ステージセクションの初期化
	StageSectionsInitialize();


	//
	playerModel_->GetWorldTransform().translation_ = stageList_.at(currentStageIndex_).groundWorld_.translation_;

}

void FieldSelectScene::Update(Input * input)
{
	//
	switch (phase_) {
	case Phase::kTitle:
		PhaseTitleUpdate();
		break;
	case Phase::kSelect:
		PhaseSelectUpdate();
		break;
	}

	modelField->Update();
	playerModel_->Update();
	//
	camera.Update();


	phaseTimer_ += Timer::GetDeltaTime();
	timer_ += Timer::GetDeltaTime();

	// 全ステージセクションの更新
	UpdateStageSectionPosition();


#ifdef USE_IMGUI

	//  ===
	ImGui::SeparatorText("ステージｓ");

	static std::string inputName;
	static std::string inputJsonName;
	int deleteIndex = -1;

	for (int i=0; i<stageList_.size(); i++)
	{
		auto& stage = stageList_.at(i);

		ImGui::Text("StageName: %s", stage.stageName_.c_str());

		ImGui::PushID(i);

		ImGui::InputText(" ", &inputName);

		ImGui::SameLine();
		if (ImGui::Button("名前変更")) {

			stage.stageName_ = inputName.c_str();
			stage.RenameStage(stage.stageName_);

			//SetJsonPath(stage);//
		}
		if (ImGui::Button("記録リセット")) {

			stage.clearTime_ = -1.0f;
			stage.evaluation_ = 0;
			stage.ElementUpdate();

		}
		if (ImGui::Button("削除")) {
			deleteIndex = i;
		}
		ImGui::PopID();


		ImGui::PushID(stage.jsonPath_.c_str());

		// jsonPath
		ImGui::Text("StageJsonPath:");
		ImGui::SameLine();

		inputJsonName = stage.jsonPath_;
		if (ImGui::InputText(" ", &inputJsonName)) {
			stage.jsonPath_ = inputJsonName;
		}
		ImGui::PopID();
		

		ImGui::Separator();
	}

	// 削除
	if (deleteIndex >= 0) {
		stageList_.erase(stageList_.begin() + deleteIndex);
	}

	if (ImGui::Button("追加")) {

		stageList_.push_back(StageSection());

		stageList_.back().Initialize();// 初期化
		SetJsonPath(stageList_.back());// JsonPathを命名
	}

	if (ImGui::Button("セーブ")) {
		SaveStageData();
	}

	// ===

	ImGui::SeparatorText("設定事項");

	ImGui::DragFloat3("Camera_Position", &camera.GetWorldPosition().x, 0.1f);
	ImGui::DragFloat("Camera_FollowSpeed_", &kTargetCameraFollowSpeed_, 0.001f);

	ImGui::DragFloat("StageSection_spancing", &spancing, 0.1f);

	ImGui::DragFloat2("StageSection_OriginOffset", &kStageSectionOriginOffset_.x, 0.1f);
	ImGui::DragFloat2("StageSection_UIElementOffset", &kStageSectionUIElementOffset_.x, 0.1f);
	ImGui::DragFloat3("StageSection_GroundOffset", &kStageSectionGroundOffset_.x, 0.1f);

#endif
}

void FieldSelectScene::Draw(Camera& camera)
{

	// したの地面描画
	for (auto& stage : stageList_) {

		stage.groundWorld_.scale_ = kModelFieldScale_;// スケールは共通

		modelField->Draw(stage.groundWorld_, camera);
	}

	playerModel_->Draw(camera);
}

void FieldSelectScene::Reset()
{

	targetCameraPositionX_ = 0.0f;

	isPlayerWalk_ = false;
	playerWalkTimer_ = 0.0f;

	timer_ = 0.0f;

	currentStageIndex_ = 0;
	prevStageIndex_ = 0;

}

static bool isFirstEvent = false;
void FieldSelectScene::PhaseTitleUpdate()
{
	// 一定時間で最初のイベ開始
	if (!isFirstEvent && phaseTimer_ > 1.0f) {
		
		EventPanel::GetInstance()->PlayEvent("title");
		isFirstEvent = true;
	}

	// 
	enum class TitlePhase {
		kAnimationWait,	// タイトルアニメーション待機
		kTriggerWait,	// SPACE待機
		kTransition,	// カメラ転移待機？
	};


	switch((TitlePhase) phaseStep_){

	case TitlePhase::kAnimationWait:

		// 終了時に、イベント側から通知を受け取る
		if (EventPanel::GetInstance()->IsTriggeredByEvent("next")) {

			phaseStep_++;

			SoundManager::GetInstance()->Play("stageSelect");//
		}

		break;
	case TitlePhase::kTriggerWait:

		// SPACEで次フェーズへ
		if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {

			phaseStep_++;

			// カメラ転移イベ開始
			EventPanel::GetInstance()->PlayEvent("transition");

		}
		break;
	case TitlePhase::kTransition:

		// イベント終了・転移待機

		// イベント側から通知を受け取る
		if (EventPanel::GetInstance()->IsTriggeredByEvent("nextPhase")) {

			phase_ = Phase::kSelect;
			phaseTimer_ = 0.0f;
			phaseStep_ = 0;

		}
		break;
	}

}

void FieldSelectScene::PhaseSelectUpdate()
{

	// 選択
	if (Input::GetInstance()->TriggerKey(DIK_LEFT)) {

		currentStageIndex_--;

		SoundManager::GetInstance()->Play("stageCursor");//
	}
	if (Input::GetInstance()->TriggerKey(DIK_RIGHT)) {

		currentStageIndex_++;

		SoundManager::GetInstance()->Play("stageCursor");//
	}

	//
	currentStageIndex_ = std::clamp(currentStageIndex_, 0, (int)stageList_.size() - 1);


	// 増減でプレイヤーを歩かせる方向を決めて初期化
	if (prevStageIndex_ != currentStageIndex_) {

		if (prevStageIndex_ < currentStageIndex_) PlayerWalkInit(1);// 増えた
		if (prevStageIndex_ > currentStageIndex_) PlayerWalkInit(-1);// 減った

	}
	prevStageIndex_ = currentStageIndex_;


	// カメラFollowの目標X
	targetCameraPositionX_ = static_cast<float>(currentStageIndex_) * spancing;

	// カメラ位置を補完する
	camera.GetWorldPosition().x = Follow(camera.GetWorldPosition().x, targetCameraPositionX_, kTargetCameraFollowSpeed_, timer_);


	// プレイヤ歩き
	if (isPlayerWalk_) {

		float t = 0.0f;

		if (playerWalkTimer_ > 0.0f) {
			t = std::clamp(playerWalkTimer_ / kPlayerWalkTime_, 0.0f, 1.0f);
		}

		// 位置補完
		playerModel_->GetWorldTransform().translation_ = Lerp(prevPlayerPosition_, targetPlayerPosition_, t);

		playerWalkTimer_ += Timer::GetDeltaTime();

		// 規定時間で
		if (playerWalkTimer_ >= kPlayerWalkTime_) {

			isPlayerWalk_ = false;
			playerWalkTimer_ = 0.0f;

			playerModel_->GetWorldTransform().translation_ = targetPlayerPosition_;

			playerModel_->ChangeAnimeIndex((int)Player::AnimePhase::kStill);
			playerModel_->GetWorldTransform().rotation_.y = -std::numbers::pi_v<float> / 2.0f;// 座標系に合わせる(前向く)

		}
	};

	// 決定
	if (Input::GetInstance()->TriggerKey(DIK_ESCAPE)) {

		Scene::RequestChange("Field", stageList_.at(currentStageIndex_).jsonPath_);

		SoundManager::GetInstance()->Play("stageSelect");//
	}
}

/*
	ステージロード
*/
void FieldSelectScene::LoadStageData()
{

	// 読込み
	if (SceneComponentLoader::GetInstance()->Load(kSaveDataJsonPath_)) {

		SceneComponentLoader* loder = SceneComponentLoader::GetInstance();

		loder->BeginGroup("saveData");

		loder->Property("stageList", stageList_);

		loder->EndGroup();

		//ロード
		loder->LoadGroup("saveData");
	}

	// ステージJsonPathがない場合は、JsonPathを設定
	for (auto& stage : stageList_) {

		if (stage.jsonPath_.empty())
			SetJsonPath(stage);

	}

}

void FieldSelectScene::SoundLoad()
{
	SoundManager::GetInstance()->LoadFile("stageSelect", "resources/Sound/se/stageSelect.mp3");
	SoundManager::GetInstance()->LoadFile("stageCursor", "resources/Sound/se/stageCursor.mp3");
}

/*
	ステージセーブ
*/
void FieldSelectScene::SaveStageData()
{

	SceneComponentLoader* loder = SceneComponentLoader::GetInstance();

	//　切り替え
	if (loder->SaveSwitchJson(kSaveDataJsonPath_)) {

		// セーブ
		loder->SaveGroup("saveData");

		SceneComponentLoader::GetInstance()->Save(kSaveDataJsonPath_);
	}

}

/*
	各StageSeqtionの初期化
*/
void FieldSelectScene::StageSectionsInitialize()
{
	for (int i = 0; i < stageList_.size(); i++)
	{
		auto& stage = stageList_.at(i);


		// 初期化
		stage.Initialize();
	
		//
		stage.ElementUpdate();


	}

	// 位置情報の初期化
	UpdateStageSectionPosition();

}

/*
	決められた幅とオフセットでステージの各セクションを配置

	地面のWorld座標から、UIElementのScreen座標を求めている
*/
void FieldSelectScene::UpdateStageSectionPosition()
{
	for (int i = 0; i < stageList_.size(); i++)
	{
		auto& stage = stageList_.at(i);

		stage.stageSeqtionPos_ = { 
			kStageSectionOriginOffset_.x + (float)i * spancing,
			kStageSectionOriginOffset_.y + 0.0f
		};

		// 1) 地面のWorld位置設定。
		stage.groundWorld_.translation_ = {
			stage.stageSeqtionPos_.x + kStageSectionGroundOffset_.x,
			stage.stageSeqtionPos_.y + kStageSectionGroundOffset_.y,
			kStageSectionGroundOffset_.z
		};

		// 2) UIElementPrefabのScreen位置を設定
		if (stage.stageUIElement_) {

			Vector2 screenPos = camera.WorldToScreen(stage.stageSeqtionPos_ + kStageSectionUIElementOffset_);

			stage.stageUIElement_->GetScreenTransform().translation_ = { screenPos.x, screenPos.y };

		}

		stage.groundWorld_.UpdateMatrix();//
		
	}

}

void FieldSelectScene::PlayerWalkInit(int direction)
{
	/*
		プレイヤー歩く　初期化
	*/

	targetPlayerPosition_ = stageList_.at(prevStageIndex_ + direction).groundWorld_.translation_;

	// 戻った際の場合、残り時間を逆算して、歩きのタイマーを調整する
	if (isPlayerWalk_ && targetPlayerPosition_ == prevPlayerPosition_) {
		playerWalkTimer_ = kPlayerWalkTime_ - playerWalkTimer_;
	}
	else {
		playerWalkTimer_ = 0.0f;
	}

	//
	isPlayerWalk_ = true;

	// 開始・ターゲット地点記録
	prevPlayerPosition_ = playerModel_->GetWorldTransform().translation_;

	playerWalkTimer_ = 0.0f;

	playerModel_->ChangeAnimeIndex((int)Player::AnimePhase::kRun);
	playerModel_->SetAnimationSpeed(4.0f);// 少し歩くの早く
	playerModel_->GetWorldTransform().rotation_.y = (std::numbers::pi_v<float>* 0.5f) * static_cast<float>(direction) + (std::numbers::pi_v<float> *0.5f);;// muki

}

void FieldSelectScene::SetJsonPath(StageSection& stage)
{
	stage.jsonPath_ = "resources/Scene/Field/stage/" + stage.stageName_ + ".json";
}


// 保存
void to_json(nlohmann::json& j, const StageSection& v)
{
	j = nlohmann::json::object();

	j["stageName"] = v.stageName_;
	j["jsonPath"] = v.jsonPath_;
	j["clearTime"] = v.clearTime_;
	j["evaluation"] = v.evaluation_;
}

// 読み込み
void from_json(const nlohmann::json& j, StageSection& v)
{
	v.stageName_ = j.at("stageName").get<std::string>();
	v.jsonPath_ = j.at("jsonPath").get<std::string>();
	v.clearTime_ = j.at("clearTime").get<float>();
	v.evaluation_ = j.at("evaluation").get<int>();
}


/*
	初期化 - いちおうクリアタイムは毎度Scene読み込み時に切り替えておく？
*/
void StageSection::Initialize()
{
	/*
		読み込み済みのAssetsとしてUIElementのPrefabを生成して、そのアドレスをゲット
	*/
	if (stageUIElement_ == nullptr) {
		stageUIElement_ = UIManager::AddUIElement("SceneUI", "stageWindow");
	}

	// 地面のワールド初期化
	groundWorld_.Initialize();
}

void StageSection::RenameStage(std::string stageName)
{
	if (stageUIElement_) {// 読み込めた

		// レイアウトに合った書き換え
		if (auto* elem = stageUIElement_->FindChild("stageText")) {
			elem->SetText(stageName);
		}
	}
}

void StageSection::ElementUpdate()
{
	// 評価ぶん、星を置き換え
	for (int i = 0; i < evaluation_; i++)
	{
		std::string tag = "star" + std::to_string(i + 1);

		// 星を置き換え
		if (auto* elem = stageUIElement_->FindChild(tag)) {
			elem->SetTexture("resources/Textures/star.png");
		}

	}

	// クリアタイム等置き換え
	if (stageUIElement_) {

		// レイアウトに合った書き換え
		if (auto* elem = stageUIElement_->FindChild("stageText")) {
			elem->SetText(stageName_);
		}
		if (auto* elem =stageUIElement_->FindChild("clearTime")) {

			if (clearTime_ < 0.0f) {
				elem->SetText("---");
			}
			else {
				// 小数点第2位まで残す（第3位以降を切り捨て）
				elem->SetText(std::to_string(std::trunc(clearTime_ * 100.0f) / 100.0f));
			}
		}

	}
}
