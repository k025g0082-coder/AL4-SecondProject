#include "ExampleGameScene.h"

#include "Engine/Game/Game.h"

#include "ImGuiManager.h"
#include "SceneComponentLoader.h"

/*
	シーンを登録する
*/
REGISTER_SCENE(ExampleGameScene);

void ExampleGameScene::Init() {

	// フェードアウト設定
	//Game::GetFade().Start(Fade::Status::FadeOut, 1.0f);

	Scene::SetSceneCamera(&camera);

	// カメラ
	camera.Initialize();

	camera.GetWorldPosition().y = 5.0f;
	camera.GetWorldPosition().z = -30.0f;

	// 照明の設定
	DirectionalLightParam param{
		.color = Vector4{1.0f, 1.0f, 1.0f, 1.0f},      // ライト色
		.direction = Vector3{0.0f, -1.0f, 1.0f},       // 上から下
		.intensity = 1.0f                              // 強さ
	};


	// 追加
	LightingManager::GetInstance()->AddLight(param);


	// スプライト
	sprite.Initialize("resources/Engine/uvChecker.png");

	// モデル
	model = Model::CreateOBJ("resources/Models/boss/boss.fbx");
	modelField = Model::CreateOBJ("resources/Models/field/field.obj");

	// アニメの番号変更
	model->ChangeAnimeIndex(2);


	// モデルにライトたちを追加
	model->SetLightSets();


	text.Init();
	text.setFont("default");

	eventText.Init();
	eventText.setFont("default");


	// レイアウト読込
	if (SceneComponentLoader::GetInstance()->Load("resources/exampleScene.json")) {

		// ※注　ポインタ
		//json& data = SceneComponentLoader::GetInstance()->GetJson();

		// カメラの情報を読み込む
		//camera.SetWorldTransform(SceneComponentLoader::GetInstance()->GetWorldTransformData("camera"));

	}


}
void ExampleGameScene::Update(Input* input) {

	// 各更新
	camera.Update();

	model->Update();

#ifdef USE_IMGUI

	ImGui::DragFloat3("CameraPosition", &camera.GetWorldPosition().x, 0.05f);

	// レイアウトセーブ
	if (ImGui::Button("Save")) {

		// ※注　ポインタ
		/*json& data = SceneComponentLoader::GetInstance()->GetJson();

		SceneComponentLoader::GetInstance()->SetWorldTransformData("camera", camera.GetWorldTransform());


		SceneComponentLoader::GetInstance()->Save("resources/exampleScene.json");*/

	}
#endif

	// 時間経過
	timer++;

}
void ExampleGameScene::Draw(Camera& camera) {

	text.SetFontSize(10);
//	text.drawString("Event: 条件はtimer >= 180", { 0,0 });


	modelField->Draw(camera);
	model->Draw(camera);


	if (visible) {
		eventText.SetFontSize(20);
//		eventText.drawString("イベント実行されました！", { 0,60 });
	}

}