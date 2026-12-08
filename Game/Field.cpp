#include "Field.h"
#include "Scene.h"

#include "Editor.h"
#include "HierarchyPanel.h"

#include "EffekseerManager.h"

#include "GameObject.h"

#include "CameraController.h"

#include "FieldObjectFactory.h"
#include "PostEffectManager.h"

#include "SoundManager.h"

#include "ImGuiManager.h"
#include "UIManager.h"
#include "SceneComponentLoader.h"

#include "FieldSelectScene.h"

#include "EventPanel.h"
#include "HierarchyPanel.h"

#include "Collision.h"

#include "Game.h"

#include "timer.h"

std::vector<Bullet> Field::bullets_;
std::vector<Bomb> Field::bombs_;

#include <utility>
#include <algorithm>


std::unordered_map<uint32_t, FieldObject*> Field::uniqueIdMap_;

Model* Field::bulletModel_ = nullptr;
Model* Field::bombModel_ = nullptr;

/*
	シーンを登録する
*/
REGISTER_SCENE(Field);

void Field::Init()
{
	// 引数取り出し
	Editor::GetSceneArgs("time", remainingSecondTimeMax_);
	Editor::GetSceneArgs("clearMinTime", fieldClearMinTime_);

	stageName_		   = Editor::GetSceneArgs("stageName");
	isTutorialMode_    = Editor::GetSceneArgs("isTutorial") == "true" ? true : false;




	// フィールド - データ読込
	if (SceneComponentLoader::GetInstance()->Load("resources/Scene/Field/field.json")) {

		// ※注　ポインタ
		SceneComponentLoader* loder = SceneComponentLoader::GetInstance();


		// ===
		loder->BeginGroup("UI");

		loder->Property("UIRemainingTimeText", UIRemainingTimeText_);

		loder->Property("UIRemainingTimeTextPosition", UIRemainingTimeTextPosition_);

		loder->Property("UIEnemyViewBackOffsetPosition", UIEnemyViewBackOffsetPosition_);
		loder->Property("UIEnemyIconOffsetPosition", UIEnemyIconOffsetPosition_);
		loder->Property("UIEnemyIconMargin" , UIEnemyIconMargin_);

		loder->EndGroup();

		/* 読込 */
		loder->LoadGroup("UI");
	}


	/*
		再読み込み時のためにリセット
	*/
	Reset();

	// 音
	SoundManager::GetInstance()->LoadFile("stageStart", "resources/Sound/se/stageStart.mp3");
	SoundManager::GetInstance()->LoadFile("stageClear", "resources/Sound/se/stageClear.mp3");
	SoundManager::GetInstance()->LoadFile("stageGameover", "resources/Sound/se/stageGameover.mp3");

	camera_.Initialize();

	// カメラセット
	Scene::SetSceneCamera(&camera_);

	/* 
		モデル
	*/

	playerModel_ = Model::CreateOBJ("resources/Models/player/player.fbx");
	gunModel_    = Model::CreateOBJ("resources/Models/gun/gun.obj");


	/* 弾 */
	bulletModel_ = Model::CreateOBJ("resources/Models/bullet/bullet.obj");

	/* 爆弾 */
	bombModel_ = Model::CreateOBJ("resources/Models/playerThrow/bomb.obj");

	/*
		エフェクト読み込み
	*/
	EffekseerManager::GetInstance()->Region("bomb", "resources/Effect/bomb.efkefc");

	// カメラコントローラー初期化
	CameraController::GetInstance()->Initialize();


	// factoryら 初期化
	EnemyFactory::Initialize();
	FieldObjectFactory::Initialize();
	FieldGimmickFactory::Initialize();
	FieldItemFactory::Initialize();

	/* 増やした / 消されたときのラムダ関数を登録しておく */
	CreateFunctionRegion();
	DeleteFunctionRegion();

	/*
		使う（ヒエラルキーを取得する）レイヤーを宣言
	*/
	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("stage");

	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("enemy");

	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("block");
	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("fieldObject");
	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("gimmick");
	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("item");

	// ロード
	FieldLoad();

	// 敵クラスに壁（障害物）のリストを登録
	Enemy::SetWalls(&blocks_);


	/*
		全敵のリスポーン - カスタムイベント登録
	*/
	EventPanel::GetInstance()->SetSceneEventCommand("enemyRespown",
		[this]() {

			for (auto& each : enemys_) {
				each->Respown();
			};
		}
	);

	/*
		画面上のUIの準備
	*/
	UIRemainingTimeText_.Init();
	UIRemainingTimeText_.setFont("default");// 一旦ね？
	

	UIEnemyViewBack_.Initialize("resources/Textures/field-back.png");

	float iconW = 72.5f;
	float iconH = 72.0f;

	for (int i = 0; i < static_cast<int>(enemys_.size()); i++)
	{
		// タイプ取得
		int type = static_cast<int>(enemys_.at(i)->GetType());

		// 
		UIEnemyIcons_.emplace_back(std::make_unique<Sprite>());

		auto& sprite = UIEnemyIcons_.back();
		sprite->Initialize("resources/Textures/enemyIcon.png");
		sprite->SetTextureRect((float)type * iconW, 0, iconW, iconH);// タイプに合わせて、対象のを切り取る
		sprite->SetColorRGBA(Vector4{ 1.0f,1.0f,1.0f,1.0f });

	}


	/*
		指定のキャンバス内にUIElementを生成
	*/
	if (!startUIElement_)
		startUIElement_ = UIManager::AddUIElement("UI", "startPopWindow");

	// 生成済みのUIElementのアドレスを取得
	if (!resultReturnUIElement_)
		resultReturnUIElement_ = UIManager::GetInstance()->FindUIElement("BaseUI", "ClearWindow");

	// 生成済みのUIElementのアドレスを取得
	if (!clearLogoUIElement_)
		clearLogoUIElement_ = UIManager::GetInstance()->FindUIElement("PopUI", "ClearLogo");
	if (!clearStarUIElement_)
		clearStarUIElement_ = UIManager::GetInstance()->FindUIElement("PopUI", "ClearStars");

	if (!gameOverLogoUIElement_)
		gameOverLogoUIElement_ = UIManager::GetInstance()->FindUIElement("PopUI", "GameOverLogo");

}

void Field::Update(Input * input)
{
	input;

	/*
		各フェーズの初期化
	*/
	if (phaseRequest_ != Phase::kNone) {
		ChangePhaseInitialize();
	}


	/*
		各フェーズの更新
	*/
	switch (phase_)
	{
		case Phase::kStart:
			PhaseStartUpdate();
			break;
		case Phase::kGame:
			PhaseGameUpdate();
			break;
		case Phase::kClear:
			PhaseClearUpdate();
			break;
		case Phase::kGameover:
			PhaseGameoverUpdate();
			break;
	}

	// 計測
	phaseTimer_ += Timer::GetDeltaTime();


	/*
	
	
		こっから共通処理

	
	*/


	/*
		UI更新
	*/
	UIEnemyViewBack_.GetScreenTransform().translation_ = { UIEnemyViewBackOffsetPosition_.x,UIEnemyViewBackOffsetPosition_.y };
	UIEnemyViewBack_.UpdateScreenTransform();

	for (int i = 0; i < (int)UIEnemyIcons_.size(); i++)
	{

		// 座標設定. 後ろのUIの座標を原点としている
		UIEnemyIcons_[i]->GetScreenTransform().translation_ = {
			.x = UIEnemyViewBackOffsetPosition_.x + UIEnemyIconOffsetPosition_.x + i * UIEnemyIconMargin_,
			.y = UIEnemyViewBackOffsetPosition_.y + UIEnemyIconOffsetPosition_.y,
		};

		//
		UIEnemyIcons_[i]->UpdateScreenTransform();

	}



	if (player_) {

		/* 
			プレイヤー更新
		*/
		player_->Update();


		//　一定の深さまで落ちたら
		if (player_->GetWorldTransform().translation_.y < kLimitFallY) {

			player_->FalledRespown();// スタート地点にリスポーン

		}

		// プレイヤー死亡
		if (player_->IsDeath() && phase_ == Phase::kGame) {
			ChangePhaseRequest(Phase::kGameover);
		}
	}


	// アプデ
	CameraController::GetInstance()->Update();

	/*
		カメラは、カメラコントローラーからコピー
	*/
	if (!Editor::IsEditorMode())
		camera_.SetCamera(CameraController::GetInstance()->GetCamera());
	

	enemyCount_ = 0;

	/* 
		敵 更新
	*/

	for (const std::unique_ptr<Enemy>& enemy : enemys_) {

		enemy->Update();

		// プレイヤーの索敵処理
		SearchPlayer(enemy.get());

		// 生きてる数だけカウント
		if (!enemy->IsDelete()) {
			enemyCount_++;
		}
	}

	// 減ってたら
	if (preEnemyCount_ > enemyCount_) {

		/*
			クリア判定 - もし敵全員いなくなったら
		*/
		if (enemyCount_ == 0 && phase_ == Phase::kGame) {

			ChangePhaseRequest(Phase::kClear);

		}

	}
	preEnemyCount_ = enemyCount_;


	/* ブロック - 更新 */
	for (const std::unique_ptr<FieldObject>& obj : blocks_) {
		obj->Update();
	}

	/* ギミック - 更新 */
	for (const std::unique_ptr<FieldGimmick>& gmk : gimmicks_) {

		gmk->Update();

		// プレイヤーとギミック判定
		if (player_)
			FieldObject::Collision(player_.get(), gmk.get());
	}

	/* アイテム - 更新 */
	for (const std::unique_ptr<FieldItem>& obj : items_) {

		obj->Update();

		// プレイヤーと当たり判定判定
		if (player_)
			FieldObject::Collision(player_.get(), obj.get());
	}

	/* 
		弾 - 更新
	*/
	for (Bullet& bullet : bullets_) {

		bullet.Update();

		// 敵、プレイヤ等　AABB接触判定
		ToBulletCollisionAllCharactor(bullet);
	}

	/*
		爆弾 - 更新
	*/
	for (Bomb& bomb : bombs_) {

		bomb.Update();

		// 地面とAABB接触判定
		ToBombCollisionAllCharactor(bomb);
	}


	std::erase_if(
		blocks_, [](std::unique_ptr<FieldObject>& obj) {
			return obj.get()->IsDelete();
		}
	);
	std::erase_if(
		gimmicks_, [](std::unique_ptr<FieldGimmick>& obj) {
			return obj.get()->IsDelete();
		}
	);
	std::erase_if(
		items_, [](std::unique_ptr<FieldItem>& obj) {
			return obj.get()->IsDelete();
		}
	);
	std::erase_if(
		bullets_, [](Bullet& b) {
			return b.IsDelete();
		}
	);
	std::erase_if(
		bombs_, [](Bomb& b) {
			return b.IsDelete();
		}
	);

#ifdef USE_IMGUI
	ImGui::Begin("FieldExample");

	if (player_)
		player_->ImGuiView();

	ImGui::Separator();


	if (ImGui::Button("クリア")) {

		phaseRequest_ = Phase::kClear;

	};
	if (ImGui::Button("ゲームオーバー")) {

		phaseRequest_ = Phase::kGameover;

	};

	ImGui::DragFloat3("clearTargetCameraPos", &clearTargetCameraPosition_.x, 0.1f);
	ImGui::DragFloat3("clearTargetCameraRot", &clearTargetCameraRotation_.x, 0.1f);


	/*
		一時停止
	*/

	if (ImGui::Button("一時停止")) {

		SetPause(true);

	};
	if (ImGui::Button("一時停止解除")) {

		SetPause(false);
		// 音全やめ
		SoundManager::GetInstance()->AllStopSound();
	};
	if (ImGui::Button("デバッグ用時間止め")) {

		isStopRemindTime_ = !isStopRemindTime_;

	};

	if (ImGui::Button("イベント")) {
		EventPanel::GetInstance()->PlayEvent("チュートリアル");
	}

	static std::string triggerTag;

	ImGui::Text("トリガー名：");
	ImGui::SameLine();

	char buf[256];
	strcpy_s(buf, triggerTag.c_str());

	ImGui::PushID("tr");
	if (ImGui::InputText("", buf, sizeof(buf))) {
		triggerTag = buf;
	}
	ImGui::PopID();

	if (ImGui::Button("イベントにトリガー発行")) {


		EventPanel::GetInstance()->NotifyTrigger(triggerTag);
	}

	ImGui::SeparatorText("UI");


	ImGui::DragFloat2("EnemyViewBackOffsetPosition", &UIEnemyViewBackOffsetPosition_.x, 0.1f);
	ImGui::DragFloat2("UIEnemyIconOffsetPosition", &UIEnemyIconOffsetPosition_.x, 0.1f);
	ImGui::DragFloat("UIEnemyIconMargin", &UIEnemyIconMargin_, 0.1f);

	ImGui::DragFloat2("TextPosition", &UIRemainingTimeTextPosition_.x, 0.1f);
	UIRemainingTimeText_.ImGuiView();

	if (ImGui::Button("save")) {

		SceneComponentLoader* loder = SceneComponentLoader::GetInstance();

		// jsonに
		if (loder->SaveSwitchJson("resources/Scene/Field/field.json")) {

			loder->SaveGroup("UI");

			// JSONファイルに保存する
			loder->Save("resources/Scene/Field/field.json");
		}
	}

	ImGui::Separator();


	if (ImGui::Button("Reload")) {

		enemys_.clear();
		blocks_.clear();
		gimmicks_.clear();
		items_.clear();

		FieldLoad();

	}
	ImGui::Text("敵共通");
	Enemy::BaseImGuiView();

	ImGui::End();
#endif

}

void Field::Reset()
{
	//
	remainingSecondTime_ = remainingSecondTimeMax_;

	CameraController::GetInstance()->Reset();

	tutorialPhaseIndex_ = 0;
	UIEnemyIcons_.clear();

	//
	player_.release();

	enemys_.clear();
	blocks_.clear();
	gimmicks_.clear();
	items_.clear();

	bullets_.clear();

	FieldObject::SetPause(false);
	Bullet::SetPause(false);

	// UIもリセット
	if (startUIElement_)
		startUIElement_->Reset();

	if (resultReturnUIElement_)
		resultReturnUIElement_->Reset();

	if (clearLogoUIElement_)
		clearLogoUIElement_->Reset();
	
	if (clearStarUIElement_) {

		clearStarUIElement_->Reset();

		// 星リセット
		for (int i = 0; i < starEvaluation_; i++)
		{
			std::string tag = "star" + std::to_string(i + 1);

			// 星を置き換え
			if (auto* elem = clearStarUIElement_->FindChild(tag)) {
				elem->SetTexture("resources/Textures/star_outline.png");
			}

		}
	}

	if (gameOverLogoUIElement_)
		gameOverLogoUIElement_->Reset();


	phaseRequest_ = Phase::kStart;// 最初はStartフェーズから


}

void Field::SetPause(bool b)
{
	// FieldObject継承してるクラスはすべて停止フラグを立てる
	FieldObject::SetPause(b);

	// 弾
	Bullet::SetPause(b);
}


/*
	チュートリアルイベの更新
*/
void Field::TutorialUpdate()
{

	/* 
		イベント側からのトリガーチェック
	*/

	// イベントの進行具合は、イベント側から通知を受け取る
	if (EventPanel::GetInstance()->IsTriggeredByEvent("nextPhase")) {

		tutorialPhaseIndex_++;//

	}


	/* 
		各条件
	*/
	switch ((TutorialPhase)tutorialPhaseIndex_)
	{
		/*
			だいたい歩いてたら次へ
		*/
		case TutorialPhase::kWalk:

			if (player_->GetWalkTimer() > 1.5f) {
				EventPanel::GetInstance()->NotifyTrigger("next");
			}

			break;

		/*
			ジャンプしたら次へ
		*/
		case TutorialPhase::kJump:

			if (Input::GetInstance()->TriggerKey(DIK_SPACE) ||
				Input::GetInstance()->PushButton(XINPUT_GAMEPAD_B)// ゲームパッドはB
				) {
				EventPanel::GetInstance()->NotifyTrigger("next");
			}

			break;

		/*
			だいたいカメラ動かしてたら次へ
		*/
		case TutorialPhase::kCameraMove:

			if (CameraController::GetInstance()->GetMovingTimer() > 1.5f) {
				EventPanel::GetInstance()->NotifyTrigger("next");
			}

			break;

		/*
			撃ったらたら次へ
		*/
		case TutorialPhase::kAttack:

			if (Input::GetInstance()->PushKey(DIK_E) ||
				Input::GetInstance()->PushButton(XINPUT_GAMEPAD_RIGHT_SHOULDER)// ゲームパッドはR
				) {
				EventPanel::GetInstance()->NotifyTrigger("next");
			}

			break;

	}
}

void Field::ChangePhaseInitialize()
{
	//
	phase_ = phaseRequest_;

	/*
		各フェーズ切り替え時の初期化
	*/
	switch (phase_)
	{
	case Phase::kStart:

		// 一時停止
		SetPause(true);

		break;
	case Phase::kGame:

		// 解除
		SetPause(false);

		// もしチュートリアルモードならここでイベント発火
		if (isTutorialMode_) {
			EventPanel::GetInstance()->PlayEvent("チュートリアル");
		}

		break;
	case Phase::kClear:

		// 一時停止
		SetPause(true);

		// 音全やめ
		SoundManager::GetInstance()->AllStopSound();

		//
		clearLogoUIElement_->PlayAnimation("pop");

		break;
	case Phase::kGameover:

		// 一時停止
		SetPause(true);

		// 音全やめ
		SoundManager::GetInstance()->AllStopSound();

		//
		gameOverLogoUIElement_->PlayAnimation("pop");


		break;
	}

	// タイマーリセット
	phaseTimer_ = 0.0f;

	// フェーズのステップも０
	phaseSectionStep_ = 0;


	//
	phaseRequest_ = Phase::kNone;

}

void Field::ChangePhaseRequest(Phase phase)
{
	phaseRequest_ = phase;

}

/*
	開始時
	player落ちるー＞スタートポップ
*/
void Field::PhaseStartUpdate()
{
	//
	enum class StartPhase {
		kFallPlayer,
		kUIPop,
		kStart
	};

	const float kFallTime  = 1.0f;
	const float kPopBreakTime = 1.0f;


	// 
	switch ((StartPhase)phaseSectionStep_) {

	case  StartPhase::kFallPlayer:

		

		// 一定時間
		if (phaseTimer_ >= kFallTime) {
			phaseSectionStep_ = (int)StartPhase::kUIPop;
			phaseTimer_ = 0.0f;//


			// 中の子要素（テキスト）を取得して文字を動的に書き換える
			//if (auto* elem = startUIElement_->FindChild("text")) {
			//	elem->SetText("Start");
			//}
			// 表示
			startUIElement_->PlayAnimation("pop");

			// 音
			SoundManager::GetInstance()->Play("stageStart");


		}

		break;
	case  StartPhase::kUIPop:

		
		// 一定時間
		if (phaseTimer_ >= kPopBreakTime) {
			phaseSectionStep_ = (int)StartPhase::kStart;
			phaseTimer_ = 0.0f;//
		}
		break;
	case  StartPhase::kStart:

		// UI閉じる開始
		startUIElement_->PlayAnimation("exit");

		// ゲームへ
		ChangePhaseRequest(Phase::kGame);

		break;
	}

}

/*
	ゲーム中
*/
void Field::PhaseGameUpdate()
{	

	/*
		EventPanelに、ウインドウの閉じる際のトリガー発行
	*/
	if (Input::GetInstance()->TriggerKey(DIK_LSHIFT) ||// 左SHIFT
		Input::GetInstance()->TriggerButton(XINPUT_GAMEPAD_A)) {// ゲームパッドはA

		EventPanel::GetInstance()->NotifyTrigger("button");

	}
	// 一時停止
	if (EventPanel::GetInstance()->IsTriggeredByEvent("fieldPlay")) {

		SetPause(false);

	}
	if (EventPanel::GetInstance()->IsTriggeredByEvent("fieldPause")) {

		SetPause(true);

		// 音全やめ
		SoundManager::GetInstance()->AllStopSound();

	}

	// チュートリアルの更新
	TutorialUpdate();
	

	// 時間経過
	if (!isStopRemindTime_)
		remainingSecondTime_ -= Timer::GetDeltaTime();
	

	if (remainingSecondTime_ <= 0.0f) { remainingSecondTime_ = 0.0f; }


	// 時間切れでゲームオーバー
	if (!player_->IsMuteki() && remainingSecondTime_ == 0.0f) {
		ChangePhaseRequest(Phase::kGameover);
	}

}

/*
	くりあ
*/
void Field::PhaseClearUpdate()
{

	//
	enum class ClearPhase {
		kUIPop,		// clarテロップ
		kStarFlick, // 星評価
		kUISelect   // リトライか選ぶ
	};

	const float kBreakTime = 1.0f;

	// 
	switch ((ClearPhase)phaseSectionStep_) {

	case  ClearPhase::kUIPop:


		// 一定時間
		if (phaseTimer_ >= kBreakTime) {
			phaseSectionStep_ = (int)ClearPhase::kStarFlick;
			phaseTimer_ = 0.0f;//

			// 音
			SoundManager::GetInstance()->Play("stageClear");

			//
			clearLogoUIElement_->PlayAnimation("move");

			//
			clearStarUIElement_->PlayAnimation("pop");


			//	プレイヤーClearPhaseの初期化
			player_->ClearPhaseInitialize();

			//
			FieldObject::SetPause(true);
			bullets_.clear();// 弾全削除


			/*
				カメラを目標地点にイージング開始。座標はプレイヤー基準
			*/
			Vector3& playerPos = player_->GetWorldTransform().translation_;

			CameraController::GetInstance()->SetOtherTransionCamera(
				clearTargetCameraPosition_ + playerPos,
				clearTargetCameraRotation_,
				2.0f,
				EasingType::InOutSine
			);

			

		}

		break;
	case  ClearPhase::kStarFlick:

		// 一定時間
		if (phaseTimer_ >= kBreakTime) {
			phaseSectionStep_ = (int)ClearPhase::kUISelect;
			phaseTimer_ = 0.0f;//

			// 星評価
			SetStarEvaluation();

			for (int i = 0; i < starEvaluation_; i++)
			{
				std::string tag = "star" + std::to_string(i + 1);

				// 星を置き換え
				if (auto* elem = clearStarUIElement_->FindChild(tag)) {
					elem->SetTexture("resources/Textures/star.png");
				}

			}

			// 星評価ゆらし
			if (starEvaluation_ > 0) {

				clearStarUIElement_->PlayAnimation("flick");

				// 音
				SoundManager::GetInstance()->Play("stageStarPop");

			}

			resultReturnUIElement_->PlayAnimation("pop");
		}

		break;
	case  ClearPhase::kUISelect:

		
		if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {

			// フェード開始
			//Game::GetFade().Start(Fade::Status::FadeOut, 1.0f);

			// データセット
			StageSection* stageSection = FieldSelectScene::GetStageSection(stageName_);

			if (stageSection) {

				// 未設定であるか、今回の方がクリアタイムが早ければ更新
				if (stageSection->clearTime_ == -1.0f || remainingSecondTimeMax_ - remainingSecondTime_ < stageSection->clearTime_) {

					float clearTime = remainingSecondTimeMax_ - remainingSecondTime_;

					// 小数点第2位まで残す（第3位以降を切り捨て） -> 12.34f
					stageSection->clearTime_ = std::trunc(clearTime * 100.0f) / 100.0f;

				}

				// 星評価も
				if (starEvaluation_ > stageSection->evaluation_) {
					stageSection->evaluation_ = starEvaluation_;
				}
				
				/*
					セーブ
				*/
				FieldSelectScene::SaveStageData();

			}

			// ステージ選択へ
			Scene::RequestChange("FieldSelectScene");
			

		}
		
		


		break;
	}
}

/*
	ゲームオーバー
*/
void Field::PhaseGameoverUpdate()
{

	//
	enum class GameOverPhase {
		kUIPop,		// game overテロップ
		kUISelect   // リトライか選ぶ
	};

	const float kBreakTime = 1.0f;

	// 
	switch ((GameOverPhase)phaseSectionStep_) {

	case  GameOverPhase::kUIPop:

		// 一定時間
		if (phaseTimer_ >= kBreakTime) {
			phaseSectionStep_ = (int)GameOverPhase::kUISelect;
			phaseTimer_ = 0.0f;//

			// 音
			SoundManager::GetInstance()->Play("stageGameover");


			//
			gameOverLogoUIElement_->PlayAnimation("move");

			//
			FieldObject::SetPause(true);
			bullets_.clear();// 弾全削除


			/*
				カメラを目標地点にイージング開始。座標はプレイヤー基準
			*/
			Vector3& playerPos = player_->GetWorldTransform().translation_;

			CameraController::GetInstance()->SetOtherTransionCamera(
				clearTargetCameraPosition_ + playerPos,
				clearTargetCameraRotation_,
				2.0f,
				EasingType::InOutSine
			);

			resultReturnUIElement_->PlayAnimation("pop");

		}

		break;
	case  GameOverPhase::kUISelect:


		if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {

			// フェード開始
			//Game::GetFade().Start(Fade::Status::FadeOut, 1.0f);

			// ステージ選択へ
			Scene::RequestChange("FieldSelectScene");


		}

		break;
	}

}


void Field::Draw(Camera& camera)
{
	for (const std::unique_ptr<FieldObject>& obj : blocks_) {
		obj->Draw(camera);
	}

	// 描画 
	if (player_)
		player_->Draw(camera);


	for (const std::unique_ptr<Enemy>& enemy : enemys_) {

		// もし死んでたら描画しない
		if (!enemy->IsDelete()) {
			enemy->Draw(camera);
		}

	}
	for (Bullet& bullet : bullets_) {
		bullet.Draw(camera);
	}

	for (Bomb& bomb : bombs_) {
		bomb.Draw(camera);
	}


	for (const std::unique_ptr<FieldGimmick>& gmk : gimmicks_) {
		gmk->Draw(camera);
	}

	for (const std::unique_ptr<FieldItem>& itm : items_) {
		itm->Draw(camera);
	}


	// UI描画
	UIEnemyViewBack_.Draw();


	// ※小数点以下切り捨て（キャスト）
	int minutes = static_cast<int>(remainingSecondTime_) / 60;
	int seconds = static_cast<int>(remainingSecondTime_) % 60;

	// 秒が1桁のときは前に "0" をつけて 2桁にする（例: 9 -> "09"）
	std::string secStr = (seconds < 10 ? "0" : "") + std::to_string(seconds);

	// 分と足して描画！！
	UIRemainingTimeText_.drawString(std::to_string(minutes) + ":" + secStr, UIRemainingTimeTextPosition_);


	//
	for (int i = 0; i < enemys_.size(); i++)
	{

		// 死んでたら暗くする
		if (enemys_[i]->IsDelete()) {
			UIEnemyIcons_[i]->SetColorRGBA(Vector4{0.2f,0.2f,0.2f,1.0f});
		}

		// 描画
		UIEnemyIcons_[i]->Draw();

	}

}
void Field::FieldLoad() {

	/* 
	
		宣言したレイヤー名のリスト内に配置されたオブジェクト全て読込
		
	*/

	for (const std::string& s : *Editor::GetAlignHierarchyLayerNames()) {
		FieldLayerLoad(s);
	}

}



void Field::FieldLayerLoad(std::string layerName)
{

	// Editorからレイヤーでしわけられた（名前で指定）ヒエラルキーリストをもらう
	auto& hierarchys = Editor::GetHierarchyModelLayer(layerName);

	// レイヤーなかったら
	if (hierarchys.empty()) return;

	/* エディター側ー＞ゲーム側に　データを受け渡す！！！！ */
	for (HierarchyNode*h : hierarchys) {

		if (h->type_ != HierarchyType::kModel) return;

		auto model = dynamic_cast<ModelNode*>(h);

		/* ヒエラルキーから,転送用データに変換する */
		GameObjectData data_ = GameObject::ConvertGameData(*model);

	
		uint32_t value;

		uint32_t defaultType = static_cast<uint32_t>(FieldObject::Type::kBlock);

		/* ファクトリーに登録された、クラス生成の型である識別idを、ヒエラルキーJSONから取得 */
		if (!model->json_.contains("objectType")) {
			
			/*** 無い場合デフォルトでブロック ***/
			value = defaultType;

			model->json_["objectType"] = defaultType;
	
		}
		else {

			// タイプ名取得
			value = model->json_["objectType"].get<uint32_t>();

			// nullなら（しつこい）
			if (value == (int)FieldObject::Type::Null)
				value = defaultType;
		}

		// タイプを記録しとく
		data_.objectID = value;

		value = 0;

		// ==読込２
		if (!model->json_.contains("subObjectType")) {

			// なければ０番
			model->json_["subObjectType"] = 0;

		}
		else {
			// タイプ名取得
			value = model->json_["subObjectType"].get<uint32_t>();
		}

		// サブタイプを記録しとく
		data_.subObjectID = value;


		/* 生成！！！！ */
		CreateGameObject(data_.objectID,data_.subObjectID, *model);

		
	}

}

/*                            */
/*   ゲームオブジェクト生成   */
/*                            */

void Field::CreateGameObject(const uint32_t& type, const uint32_t& subType, ModelNode& hierarchy)
{
	//
	if (type == (uint32_t)FieldObject::Type::Null)
		return;


	/* ヒエラルキーから,転送用データに変換する */
	GameObjectData data_ =
		GameObject::ConvertGameData(hierarchy);

	/* クローンを生成 */
	data_.model = data_.model->Clone();


	data_.objectID = type;
	data_.subObjectID = subType;

	//
	// シーン側に,それぞれのタイプに登録された、SubIDで振り分けられたラムダ式をまとめて実行して生成！！！	
	//

	// キー
	FieldObject::Type type_ = static_cast<FieldObject::Type>(type);

	FieldObject* object = nullptr;

	switch (type_) {

	//
	//  * プレイヤー *
	//
	case FieldObject::Type::kPlayer:

		/* もうすでにいる場合 */
		if (player_ != nullptr) {
			player_.release();
		}

		player_ = std::make_unique<Player>(playerModel_, data_, &hierarchy.json_);
		player_->Initialize();
		player_->SetGunModel(gunModel_);

		// Followするターゲット登録
		CameraController::GetInstance()->SetTarget(player_.get());

		CameraController::GetInstance()->SetFollowTargetOffset(
			Vector3{ 0.038f,6.141f,-9.066f },
			Vector3{ 0.580f,-0.042f,-0.000f }
		);

		// 敵にも登録
		Enemy::SetPlayer(player_.get());


		/* bloomテスト */
		///PostEffectManager::GetInstance()->AddBloomModel(playerModel_, &player_->GetWorldTransform());


		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = player_.get();
		object = player_.get();

		break;

	//
	//    ブロック
	//
	case FieldObject::Type::kBlock:

		blocks_.push_back(
			std::move(
				FieldObjectFactory::Create(
					static_cast<FieldObject::BlockType>(data_.subObjectID), data_, &hierarchy.json_)));

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = blocks_.back().get();
		object = blocks_.back().get();

		break;

	//
	//    ギミック
	//
	case FieldObject::Type::kGimmick:

		gimmicks_.push_back(
			std::move(
				FieldGimmickFactory::Create(
					static_cast<FieldGimmick::GimmickType>(data_.subObjectID), data_, &hierarchy.json_)));

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = gimmicks_.back().get();
		object = gimmicks_.back().get();

		break;

	//
	//    アイテム
	//
	case FieldObject::Type::kItem:

		items_.push_back(
			std::move(
				FieldItemFactory::Create(
					static_cast<FieldItem::ItemType>(data_.subObjectID), data_, &hierarchy.json_)));

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = items_.back().get();
		object = items_.back().get();

		break;

	//
	//    敵
	//
	case FieldObject::Type::kEnemy:

		enemys_.push_back(
			std::move(
				EnemyFactory::Create(
					static_cast<Enemy::EnemyType>(data_.subObjectID), data_, &hierarchy.json_)));

		// もし生成時にリスポーンであれば - チュートリアルの場合は最初にリスポーンしない.
		if (enemys_.back()->GetRespownType() == Enemy::RespownType::kInitialize) {

			if (!isTutorialMode_)
				enemys_.back()->Respown();

		}

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = enemys_.back().get();
		object = enemys_.back().get();

		break;
	}

	// 例えばFieldObjectTypeが１１とかだったりしたらnullなので・・
	if (object) {
		//
		object->Initialize();
	
		// 各FieldObjectの、uniqueIDを記録
		RecordUniqueId(object);

	}
}


void Field::CreateFunctionRegion()
{
	//
	//     エディタ側で実行される、生成関数の登録
	//
	
	auto& createFunc = Editor::GetInstance()->GetHierarchyPanel().gameObjectAdd_;

	//
	createFunc = [this](const uint32_t& type, const uint32_t& subType,ModelNode& hierarchy) {

		CreateGameObject(type,subType, hierarchy);

	};

}
void Field::DeleteFunctionRegion()
{
	//
	//     エディタ側で実行される、削除関数の登録
	//

	auto& deleteFunc = Editor::GetInstance()->GetHierarchyPanel().gameObjectDelete_;

	//
	deleteFunc = [this](ModelNode& hierarchy) {

		// テンプレート削除関数をつかって検索
		if (DeleteObject(blocks_, hierarchy))return;
		if (DeleteObject(gimmicks_, hierarchy))return;

	};

}

void Field::AddBullet(Bullet::OwnerType type, Vector3 position, Vector3 velocity)
{
	auto& bullet = bullets_.emplace_back();

	// 初期化
	bullet.Initialize(bulletModel_,type,position,velocity);

}

void Field::AddBomb(Vector3 position, Vector3 velocity, Vector3 gravity)
{
	auto& bomb = bombs_.emplace_back();

	// 初期化
	bomb.Initialize(bombModel_, position, velocity, gravity);

}


void Field::RecordUniqueId(FieldObject* object)
{
	// UniqueIDを取り出して記録
	uniqueIdMap_[object->GetUniqueID()] = object;

}

/*
	プレイヤーとの索敵処理
*/
void Field::SearchPlayer(Enemy* enemy)
{
	if ( enemy->GetPhase() == Enemy::Phase::kFinded ) return;// もう見つかってたらreturn


	// ＊ﾌｨﾙﾀｰ１.. もしプレイヤー座標が、敵の詮索外なら早期returnする
	if (Distance(player_->GetWorldTransform().translation_, enemy->GetWorldTransform().translation_) > Enemy::kSearchPlayerRange) {
		return;
	}

	// 判定用のSphere
	Sphere sphere = {
		.center = enemy->GetWorldTransform().translation_,
		.radius = Enemy::kSearchPlayerRange
	};

	/* 
		1) 全てのブロックとのRay判定
	*/
	for (const std::unique_ptr<FieldObject>& obj : blocks_) {

		/*
			＊ﾌｨﾙﾀｰ２.. 敵を中心とした球体の詮索範囲に接触していないAABBは、レイを飛ばすのに値しないのでcontinue
		*/
		// 玉とAABBの判定
		if (!IsCollision(sphere, obj->GetAABB())) continue;

		/*
			2) 敵とプレイヤーとの方向ベクトルからRayをつくる
		*/
		Vector3& playerPos = player_->GetWorldTransform().translation_;
		Vector3& enemyPos  = enemy->GetWorldTransform().translation_;


		Ray ray = {
			.origin = enemy->GetWorldTransform().translation_,// 敵からRayを飛ばす
			.direction = Normalize(playerPos - enemyPos)// プレイヤー座標 - 敵の座標
		};

		/*
			3) 敵からRayを飛ばして、当たったら帰る（障害物にさえぎられているので）
		*/
		float distance = 0.0f;// ?
		if (IntersectRayAABB(ray, obj->GetAABB(), distance)) {

			// 敵からRayを飛ばして、プレイヤーより手前の障害物なら遮蔽
			if (distance < Distance(enemyPos, playerPos)) {
				return;
			}

		}

	}


	/* ここまでたどりついたら誰にもあたっていない */


	// 発見処理！！
	enemy->FindPlayer();
}

/*
	最後の星評価

	いちばんはやいたいむをきめて、
	３・・　そのたいむいない
	２・・　そっから１０びょういない
	１・・　そっから２０びょういない

*/
void Field::SetStarEvaluation()
{
	if (remainingSecondTime_ <= fieldClearMinTime_) {
		starEvaluation_ = 3;
	}
	else if (remainingSecondTime_ <= fieldClearMinTime_ + 10.0f) {
		starEvaluation_ = 2;
	}
	else if (remainingSecondTime_ <= fieldClearMinTime_ + 20.0f) {
		starEvaluation_ = 1;
	}
	else {
		starEvaluation_ = 0;
	}

}

void Field::ToBombCollisionAllCharactor(Bomb& bomb)
{

	// 共通 - オブジェクトにあたると爆破
	for (const std::unique_ptr<FieldObject>& block : blocks_) {

		if (IsCollision(block->GetAABB(), bomb.GetAABB())) {

			// 爆破！！！
			bomb.ProcessBomb();

			// 全敵が直径内にいたなら、大ダメージ
			for (const std::unique_ptr<Enemy>& enemy : enemys_) {

				if (enemy->IsDelete()) continue;

				// 敵に被弾
				if (Distance( bomb.GetWorldPosition(), enemy->GetWorldTransform().translation_ ) < Bomb::kBombRadius ) {

 					enemy->Damage(20);
					
					// ないす　表示
					bomb.PopNiceSpeech();

				}

			}

		}
	}
}

void Field::ToBulletCollisionAllCharactor(Bullet& bullet)
{
	// プレイヤー
	if (bullet.GetOwerType() != Bullet::OwnerType::kPlayer) {

		if (IsCollision(player_->GetAABB(), bullet.GetAABB())) {

			player_->CollisionBullet();
			bullet.CollisionCharactor();

		}
	}

	// 全敵
	if (bullet.GetOwerType() != Bullet::OwnerType::kEnemy) {

		for (const std::unique_ptr<Enemy>& enemy : enemys_) {

			if (enemy->IsDelete()) continue;
			
			if (IsCollision(enemy->GetAABB(), bullet.GetAABB())) {
				enemy->CollisionBullet();
				bullet.CollisionCharactor();
			}
		}
	}

	// 共通 - オブジェクトにあたると消える
	for (const std::unique_ptr<FieldObject>& block : blocks_) {

		if (IsCollision(block->GetAABB(), bullet.GetAABB())) {
			block->CollisionBullet();
			bullet.CollisionCharactor();
		}
	}
}
//
//std::unique_ptr<GameObject> FieldExample::ConvertHierarchyToGameObject(std::string hierarchyLayerName,Hierarchy<Model> hierarchy)
//{
//	/* ヒエラルキーのレイヤー名と、一致しなかったら */
//	if (hierarchy.name_ != hierarchyLayerName) 
//		return nullptr;
//
//
//	// キャスト
//	auto* world = dynamic_cast<WorldTransform*>(hierarchy.transform_.get());
//
//	GameObjectData data_;
//
//	/* ヒエラルキーから情報取り出す */
//	data_.position = world->translation_;
//	data_.rotation = world->rotation_;
//	data_.scale = world->scale_;
//
//	//
//	/* モデルそのまんま渡してるから、多分いつかCloneとかするかな..でも個別に色変えたい場合とかはだけどポインタだから全部変わる・・うーｎ */
//	//
//
//	std::unique_ptr<GameObject> result;
//
//
//}
//
