#pragma once
#include "Scene.h"

#include "Sprite.h"
#include "Model.h"
#include "Text.h"
#include "Camera.h"

#include "Input.h"

#include "UIElement.h"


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

	Camera camera;

	Sprite sprite;
	Model* model = nullptr;
	Model* modelField = nullptr;

	//
	UIElement* fieldUISection_ = nullptr;

	Text text;
	Text eventText;

};

