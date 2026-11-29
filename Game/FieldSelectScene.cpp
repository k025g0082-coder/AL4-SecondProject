#include "FieldSelectScene.h"

#include "UIManager.h"

/*
	シーンを登録する
*/
REGISTER_SCENE(FieldSelectScene);

void FieldSelectScene::Init()
{
	//
	Scene::SetSceneCamera(&camera);

	// カメラ
	camera.Initialize();

	camera.GetWorldPosition().y = 5.0f;
	camera.GetWorldPosition().z = -30.0f;


	/*
		指定のキャンバス内にUIElementを生成
	*/
	//fieldUISection_ = UIManager::AddUIElement("UI", "window");

	//// 中の子要素（テキスト）を取得して文字を動的に書き換える
	//if (auto* elem = fieldUISection_->FindChild("tex")) {
	//	elem->SetText("stage11");
	//}
}

void FieldSelectScene::Update(Input * input)
{
	//
	if (Input::GetInstance()->TriggerKey(DIK_ESCAPE)) {
		Scene::RequestChange("Field", "resources/Scene/Field/stage/stage1.json");
	}
}

void FieldSelectScene::Draw()
{

}
