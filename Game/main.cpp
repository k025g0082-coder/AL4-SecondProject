#include "PonikoEngine.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{

	PonikoEngine::Initialize(L"Sample");

	// 初期Gameシーンの登録
	//Game::GetInstance()->StartGameScene("ExampleTitleScene");
	Game::GetInstance()->StartGameScene("Field");
	//Game::GetInstance()->StartGameScene("ExampleGameScene");


	while (!WinApp::GetInstance()->ProcessMessage())
	{

		PonikoEngine::Update();
		PonikoEngine::Draw();

	}

	PonikoEngine::Finalize();

	return 0;
}