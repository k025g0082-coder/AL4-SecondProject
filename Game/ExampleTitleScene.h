#pragma once
#include "Scene.h"
#include "Text.h"
#include "Input.h"

#include "Camera.h"

class ExampleTitleScene : public Scene {
public:

	ExampleTitleScene(): Scene("ExampleTitleScene") {}

	void Init() override;
	void Update(Input* input) override;
	void Draw(Camera& camera) override;

	int timer = 0;

	bool visible = false;

private:
	Text text;
	Text text2;
	Camera camera_;
};
