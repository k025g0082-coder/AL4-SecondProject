#pragma once
#include "Scene.h"

#include "Sprite.h"
#include "Model.h"
#include "Text.h"
#include "Camera.h"

#include "Input.h"

class ExampleGameScene :
    public Scene
{
public:
	ExampleGameScene() : Scene("ExampleGameScene") {}

	void Init() override;
	void Update(Input* input) override;
	void Draw(Camera& camera) override;

	int timer = 0;

	bool visible = false;

private:

	Camera camera;

	Sprite sprite;
	Model* model = nullptr;
	Model* modelField = nullptr;

	Text text;
	Text eventText;

};

