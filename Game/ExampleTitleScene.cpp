#include "ExampleTitleScene.h"

#include "ExampleGameScene.h"

#include "Game.h"
#include "WinApp.h"


/*
	シーンを登録する
*/
REGISTER_SCENE(ExampleTitleScene);


void ExampleTitleScene::Init() {

	// フェードアウト設定
	Game::GetFade().Start(Fade::Status::FadeIn, 1.0f);

	// 文字の設定をまとめたレイアウト
	fontLayout layout{

		.textSize = 30,
		.textColor = Vector3{ 255,255,255 },

		.outlineSize = 10,
		.outlineColor = Vector3{ 0,0,0 },
		.isOutlineBlur = true

	};

	// レイアウトをセット
	text.SetFontLayout(layout);
	text2.SetFontLayout(layout);

	// テキストの初期化
	text.Init();
	text.setFont("default");

	text2.Init();
	text2.setFont("default");

}
void ExampleTitleScene::Update(Input* input){

	// スペースキーでGameシーンに切り替える
	if (input->TriggerKey(DIK_SPACE)) {
		Scene::RequestChange("ExampleGameScene");
	}

}

void ExampleTitleScene::Draw(Camera& camera){

	// 中央
	Vector2 pos{
		(float)WinApp::GetInstance()->GetClientWidth() / 2.0f,
		(float)WinApp::GetInstance()->GetClientHeight() / 2.0f
	};

	//text.drawString("PonikoEngine", { 0,0 });

	//text2.SetFontSize(10);
	//text2.drawString("Spaceでスタート", pos,TextAnchor::Center);

}