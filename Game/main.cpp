#include "PonikoEngine.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{

	PonikoEngine::Initialize(L"Sample");

	// 初期Gameシーンの登録
	//Game::GetInstance()->StartGameScene("ExampleTitleScene");
	Game::GetInstance()->StartGameScene("Field", "resources/Scene/Field/stage/stage-grass.json");
	//Game::GetInstance()->StartGameScene("ExampleGameScene");
	//Game::GetInstance()->StartGameScene("FieldSelectScene");
	//Scene::RequestChange("Field", "resources/Scene/Field/stage/stage1.json");

	while (!WinApp::GetInstance()->ProcessMessage())
	{

		PonikoEngine::Update();
		PonikoEngine::Draw();

	}

	PonikoEngine::Finalize();

	return 0;
}